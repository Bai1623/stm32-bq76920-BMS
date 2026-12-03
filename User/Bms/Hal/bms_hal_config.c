/*
 * Copyright (C) 2021-2099 PLKJ Development Team
 *
 * SPDX-License-Identifier: CC BY-NC 4.0
 *
 * http://creativecommons.org/licenses/by-nc/4.0/
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */
#include "bms_hal_config.h"

#include "drv_softi2c_bq769x0.h"

void BMS_HalCfgSCDDelaySet(BMS_SCDDelayTypedef SCDDelay)
{
	BQ769X0_SCDDelaySet((BQ769X0_SCDDelayTypedef)SCDDelay);
}

void BMS_HalCfgOCDDelaySet(BMS_OCDDelayTypedef OCDDelay)
{
	BQ769X0_OCDDelaySet((BQ769X0_OCDDelayTypedef)OCDDelay);
}

void BMS_HalCfgUVDelaySet(BMS_UVDelayTypedef UVDelay)
{
	BQ769X0_UVDelaySet((BQ769X0_UVDelayTypedef)UVDelay);
}

void BMS_HalCfgOVDelaySet(BMS_OVDelayTypedef OVDelay)
{
	BQ769X0_OVDelaySet((BQ769X0_OVDelayTypedef)OVDelay);
}

void BMS_HalCfgUVPThresholdSet(uint16_t UVPThreshold)
{
	BQ769X0_UVPThresholdSet(UVPThreshold);
}

void BMS_HalCfgOVPThresholdSet(uint16_t OVPThreshold)
{
	BQ769X0_OVPThresholdSet(OVPThreshold);
}



#ifdef BMS_STATS_FLASH_ENABLED
#include "stm32f1xx_hal.h"

#define STATS_PAGE_BASE 0x0800F800UL
#define STATS_PAGE_BYTES 0x400UL
#define STATS_PAGE_COUNT 2U
#define STATS_FORMAT_V1 1U
#define STATS_FORMAT_V2 2U
#define STATS_V2_MAX_TOTAL 0xFFFFFFFFFFFFULL
#define STATS_COMMITTED 0xB55AU

enum { STATS_CRC = 7, STATS_COMMIT = 9, STATS_WORDS = 10 };
typedef struct
{
	uint16_t words[STATS_WORDS];
} StatsRecord;

static uint32_t StatsReadU32(const uint16_t *words)
{
	return words[0] | ((uint32_t)words[1] << 16);
}

static uint32_t StatsCrc(const StatsRecord *record)
{
	uint32_t crc = UINT32_MAX;
	for (unsigned i = 0; i < STATS_CRC; i++)
	{
		crc ^= record->words[i];
		for (unsigned bit = 0; bit < 16; bit++)
		{
			crc = (crc >> 1) ^ ((crc & 1U) ? 0xEDB88320UL : 0U);
		}
	}
	return ~crc;
}

static bool StatsIsErased(const StatsRecord *record)
{
	for (unsigned i = 0; i < STATS_WORDS; i++)
	{
		if (record->words[i] != UINT16_MAX)
		{
			return false;
		}
	}
	return true;
}

static uint32_t StatsFindLatest(StatsRecord *latest, uint32_t freeSlots[STATS_PAGE_COUNT])
{
	uint32_t latestAddress = 0;
	uint32_t latestSequence = 0;

	for (unsigned page = 0; page < STATS_PAGE_COUNT; page++)
	{
		uint32_t base = STATS_PAGE_BASE + page * STATS_PAGE_BYTES;
		freeSlots[page] = 0;
		for (uint32_t offset = 0; offset + sizeof(StatsRecord) <= STATS_PAGE_BYTES;
		     offset += sizeof(StatsRecord))
		{
			uint32_t address = base + offset;
			const StatsRecord *record = (const StatsRecord *)(uintptr_t)address;
			if (freeSlots[page] == 0 && StatsIsErased(record))
			{
				freeSlots[page] = address;
			}
			if (record->words[STATS_COMMIT] != STATS_COMMITTED ||
			    (record->words[6] != STATS_FORMAT_V1 && record->words[6] != STATS_FORMAT_V2) ||
			    StatsReadU32(&record->words[STATS_CRC]) != StatsCrc(record))
			{
				continue;
			}

			uint32_t sequence = StatsReadU32(record->words);
			uint32_t difference = sequence - latestSequence;
			if (latestAddress == 0 || (difference != 0 && difference < 0x80000000UL))
			{
				*latest = *record;
				latestAddress = address;
				latestSequence = sequence;
			}
		}
	}
	return latestAddress;
}

bool BMS_HalLoadDischargeStats(uint64_t *total, uint16_t *capacityMah)
{
	StatsRecord latest;
	uint32_t freeSlots[STATS_PAGE_COUNT];
	if (StatsFindLatest(&latest, freeSlots) == 0)
	{
		return false;
	}
	*total = StatsReadU32(&latest.words[2]);
	*capacityMah = 0;
	if (latest.words[6] == STATS_FORMAT_V2)
	{
		*total |= (uint64_t)latest.words[4] << 32;
		*capacityMah = latest.words[5];
	}
	else
	{
		*total |= (uint64_t)StatsReadU32(&latest.words[4]) << 32;
	}
	return true;
}

bool BMS_HalSaveDischargeStats(uint64_t total, uint16_t capacityMah)
{
	// Preserve the full legacy counter if it cannot fit in a V2 record.
	if (capacityMah != 0 && total > STATS_V2_MAX_TOTAL)
	{
		return false;
	}
	StatsRecord latest;
	StatsRecord next;
	uint32_t freeSlots[STATS_PAGE_COUNT];
	uint32_t latestAddress = StatsFindLatest(&latest, freeSlots);
	uint32_t sequence = latestAddress ? StatsReadU32(latest.words) + 1U : 0U;
	unsigned page = latestAddress ? (latestAddress - STATS_PAGE_BASE) / STATS_PAGE_BYTES : 0U;

	next.words[0] = (uint16_t)sequence;
	next.words[1] = (uint16_t)(sequence >> 16);
	for (unsigned i = 0; i < 4; i++)
	{
		next.words[2 + i] = (uint16_t)(total >> (16U * i));
	}
	next.words[6] = STATS_FORMAT_V1;
	if (capacityMah != 0)
	{
		next.words[5] = capacityMah;
		next.words[6] = STATS_FORMAT_V2;
	}
	uint32_t crc = StatsCrc(&next);
	next.words[STATS_CRC] = (uint16_t)crc;
	next.words[STATS_CRC + 1] = (uint16_t)(crc >> 16);
	next.words[STATS_COMMIT] = STATS_COMMITTED;

	if (HAL_FLASH_Unlock() != HAL_OK)
	{
		return false;
	}

	uint32_t address = freeSlots[page];
	HAL_StatusTypeDef status = HAL_OK;
	if (address == 0)
	{
		// Keep the newest valid record on the other page until this write commits.
		page ^= 1U;
		address = STATS_PAGE_BASE + page * STATS_PAGE_BYTES;
		FLASH_EraseInitTypeDef erase = {0};
		uint32_t pageError;
		erase.TypeErase = FLASH_TYPEERASE_PAGES;
		erase.PageAddress = address;
		erase.NbPages = 1;
		status = HAL_FLASHEx_Erase(&erase, &pageError);
	}

	// A power cut before the final halfword leaves the record uncommitted.
	for (unsigned i = 0; status == HAL_OK && i < STATS_WORDS; i++)
	{
		if (next.words[i] != UINT16_MAX)
		{
			status = HAL_FLASH_Program(FLASH_TYPEPROGRAM_HALFWORD,
			                           address + 2U * i, next.words[i]);
		}
	}
	HAL_FLASH_Lock();
	return status == HAL_OK;
}
#endif

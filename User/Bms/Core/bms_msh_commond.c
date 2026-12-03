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
#include <rtthread.h>
#include <stdio.h>

#include "bms_hal_control.h"
#include "bms_hal_monitor.h"

#include "bms_monitor.h"
#include "bms_analysis.h"
#include "bms_energy.h"
#include "bms_info.h"
#include "bms_global.h"



#define DBG_TAG "cmd"
#define DBG_LVL DBG_LOG
#include "rtdbg.h"



/***************************************** 控制类 *********************************/

/* 睡眠唤醒由命令控制不合理，应该由系统控制
static void BMS_CmdWakeup(void)
{
	BMS_HalCtrlWakeup();
}
MSH_CMD_EXPORT(BMS_CmdWakeup, wakeup);


static void BMS_CmdSleep(void)
{
	BMS_HalCtrlSleep();
}
MSH_CMD_EXPORT(BMS_CmdSleep, sleep);
*/


static void BMS_CmdOpenDSG(void)
{
	BMS_GlobalParam.Discharge = BMS_STATE_ENABLE;
}
MSH_CMD_EXPORT(BMS_CmdOpenDSG, Open DSG);



static void BMS_CmdCloseDSG(void)
{
	BMS_GlobalParam.Discharge = BMS_STATE_DISABLE;
}
MSH_CMD_EXPORT(BMS_CmdCloseDSG, Close DSG);



static void BMS_CmdOpenCHG(void)
{
	BMS_GlobalParam.Charge = BMS_STATE_ENABLE;
}
MSH_CMD_EXPORT(BMS_CmdOpenCHG, Open CHG);



static void BMS_CmdCloseCHG(void)
{
	BMS_GlobalParam.Charge = BMS_STATE_DISABLE;
}
MSH_CMD_EXPORT(BMS_CmdCloseCHG, Close CHG);





static void BMS_CmdOpenBalance(void)
{
	BMS_GlobalParam.Balance = BMS_STATE_ENABLE;
}
MSH_CMD_EXPORT(BMS_CmdOpenBalance, Open Balance);



static void BMS_CmdCloseBalance(void)
{
	BMS_GlobalParam.Balance = BMS_STATE_DISABLE;
} 
MSH_CMD_EXPORT(BMS_CmdCloseBalance, Close Balance);





static void BMS_CmdLoadDetect(void)
{
	if (Bms_HalMonitorLoadDetect() == true)
	{
		LOG_I("Load Detected");
	}
	else
	{		
		LOG_I("No Load Was Detected");
	}
}
MSH_CMD_EXPORT(BMS_CmdLoadDetect, Load Detect);





static void BMS_CmdOpenInfo(void)
{
	BMS_InfoSetPrintf(BMS_STATE_ENABLE);
}
MSH_CMD_EXPORT(BMS_CmdOpenInfo, Open Info Printf);


static void BMS_CmdCloseInfo(void)
{
	BMS_InfoSetPrintf(BMS_STATE_DISABLE);
}
MSH_CMD_EXPORT(BMS_CmdCloseInfo, Close Info Printf);

static void BMS_CmdCycleStats(void)
{
	char str[64];

	rt_enter_critical();
	uint32_t cycles = BMS_AnalysisData.LoopCount;
	float remainderAh = BMS_AnalysisData.CapacityLoop;
	rt_exit_critical();

	double totalAh = (double)cycles * BMS_AnalysisData.CapacityRated + remainderAh;
	rt_kprintf("Equivalent discharge cycles: %u\r\n", (unsigned int)cycles);
	sprintf(str, "Total discharged: %.3f Ah\r\n", totalAh);
	rt_kprintf("%s", str);
	sprintf(str, "Discharged toward next cycle: %.3f Ah\r\n", remainderAh);
	rt_kprintf("%s", str);
}
MSH_CMD_EXPORT(BMS_CmdCycleStats, Show discharge statistics);

static void BMS_CmdSoh(void)
{
	rt_enter_critical();
	uint16_t capacityMah = BMS_AnalysisData.MeasuredCapacityMah;
	uint8_t health = BMS_AnalysisData.SOH;
	rt_exit_critical();

	if (capacityMah == 0)
	{
		rt_kprintf("SOH unavailable: no qualified discharge\r\n");
		return;
	}
	rt_kprintf("Measured discharge capacity: %u mAh\r\n", (unsigned int)capacityMah);
	rt_kprintf("Capacity SOH: %u%%\r\n", (unsigned int)health);
}
MSH_CMD_EXPORT(BMS_CmdSoh, Show measured battery health);
/**********************************************************************************/










/***************************************** 传感数据 *********************************/

/**********************************************************************************/






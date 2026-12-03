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
#ifndef __BMS_ANALYSIS_H__
#define __BMS_ANALYSIS_H__


#include <stdint.h>




typedef struct
{
	// 这三个值目前不用管
	uint8_t SOH;	// Capacity health, rounded percent
	uint16_t MeasuredCapacityMah;	// Zero until a qualified discharge completes
	uint8_t SOP;	// 电池包SOP值	
	uint8_t SOE;	// 电池包SOE值


	uint32_t LoopCount;			// Complete equivalent discharge cycles
	float CapacityLoop;			// Discharged capacity toward the next cycle (Ah)
	

	// 下面的值已经实现了
	float SOC;					// 电池包SOC值(剩余电量百分比)

	float AverageVoltage;		// 单体平均电压值(V)
	float MaxVoltageDifference;	// 单体电芯最大电压差(V)
	float PowerReal;			// 电池包实时功率(W)
	float CellVoltMax;			// 单体电芯最大电压(V)
	float CellVoltMin;			// 单体电芯最小电压(V)
	
	float CapacityRated;		// 电池包额定容量(Ah)
	float CapacityReal;			// 电池包实际容量(Ah)  		计算方法得进行一次完整的充放电计算
	float CapacityRemain;		// 电池包剩余容量(Ah)
}BMS_AnalysisDataTypedef;


extern BMS_AnalysisDataTypedef BMS_AnalysisData;



void BMS_AnalysisInit(void);



#endif


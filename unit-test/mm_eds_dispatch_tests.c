/************************************************************************
 * NASA Docket No. GSC-19,200-1, and identified as "cFS Draco"
 *
 * Copyright (c) 2023 United States Government as represented by the
 * Administrator of the National Aeronautics and Space Administration.
 * All Rights Reserved.
 *
 * Licensed under the Apache License, Version 2.0 (the "License"); you may
 * not use this file except in compliance with the License. You may obtain
 * a copy of the License at http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 ************************************************************************/

/**
 * @file
 *   Unit tests for mm_dispatch.c
 */

/* ======== */
/* Includes */
/* ======== */

#include "mm_cmds.h"
#include "mm_dispatch.h"
#include "mm_eventids.h"
#include "mm_fcncodes.h"
#include "mm_msgdefs.h"
#include "mm_msgids.h"
#include "mm_test_utils.h"
#include "mm_utils.h"

#include "cfe.h"
#include "utassert.h"
#include "utstubs.h"
#include "uttest.h"

#include "mm_eds_dispatcher.h"

/*
**********************************************************************************
**          TEST CASE FUNCTIONS
**********************************************************************************
*/

void Test_MM_TaskPipe(void)
{
    /*
     * Test Case For:
     * void MM_TaskPipe
     */
    CFE_SB_Buffer_t UtBuf;

    UT_SetDeferredRetcode(UT_KEY(CFE_EDSMSG_Dispatch), 1, CFE_SUCCESS);

    memset(&UtBuf, 0, sizeof(UtBuf));
    UtAssert_VOIDCALL(MM_TaskPipe(&UtBuf));
}

static uint32 UT_ResetCountAtDispatch;

static int32
UT_Hook_RecordResetCount(void *UserObj, int32 StubRetcode, uint32 CallCount, const UT_StubContext_t *Context)
{
    UT_ResetCountAtDispatch = UT_GetStubCount(UT_KEY(MM_ResetHk));
    return StubRetcode;
}

void Test_MM_TaskPipe_ResetHk(void)
{
    CFE_SB_Buffer_t UtBuf;
    CFE_SB_MsgId_t  MsgId;

    memset(&UtBuf, 0, sizeof(UtBuf));
    UT_SetHookFunction(UT_KEY(CFE_EDSMSG_Dispatch), UT_Hook_RecordResetCount, NULL);

    /* Accepted ground command: last action data is cleared before the handler runs */
    MsgId = CFE_SB_ValueToMsgId(MM_CMD_MID);
    UT_SetDataBuffer(UT_KEY(CFE_MSG_GetMsgId), &MsgId, sizeof(MsgId), false);
    UT_SetDeferredRetcode(UT_KEY(CFE_EDSMSG_Dispatch), 1, CFE_SUCCESS);
    UtAssert_VOIDCALL(MM_TaskPipe(&UtBuf));
    UtAssert_STUB_COUNT(CFE_EDSMSG_Dispatch, 1);
    UtAssert_UINT32_EQ(UT_ResetCountAtDispatch, 1);

    /* Rejected ground command */
    UT_SetDataBuffer(UT_KEY(CFE_MSG_GetMsgId), &MsgId, sizeof(MsgId), false);
    UT_SetDeferredRetcode(UT_KEY(CFE_EDSMSG_Dispatch), 1, CFE_STATUS_WRONG_MSG_LENGTH);
    UtAssert_VOIDCALL(MM_TaskPipe(&UtBuf));
    UtAssert_UINT32_EQ(MM_AppData.HkTlm.Payload.CommandErrorCounter, 1);
    UtAssert_UINT32_EQ(UT_ResetCountAtDispatch, 2);

    /* Housekeeping request: last action data is kept so it can be reported */
    MsgId = CFE_SB_ValueToMsgId(MM_SEND_HK_MID);
    UT_SetDataBuffer(UT_KEY(CFE_MSG_GetMsgId), &MsgId, sizeof(MsgId), false);
    UT_SetDeferredRetcode(UT_KEY(CFE_EDSMSG_Dispatch), 1, CFE_SUCCESS);
    UtAssert_VOIDCALL(MM_TaskPipe(&UtBuf));
    UtAssert_STUB_COUNT(CFE_EDSMSG_Dispatch, 3);
    UtAssert_STUB_COUNT(MM_ResetHk, 2);
}

/*
 * Register the test cases to execute with the unit test tool
 */
void UtTest_Setup(void)
{
    UtTest_Add(Test_MM_TaskPipe, MM_Test_Setup, MM_Test_TearDown, "Test_MM_TaskPipe");
    UtTest_Add(Test_MM_TaskPipe_ResetHk, MM_Test_Setup, MM_Test_TearDown, "Test_MM_TaskPipe_ResetHk");
}

/*
** ###################################################################
**
**     Copyright 2023-2026 NXP
**
**     Redistribution and use in source and binary forms, with or without modification,
**     are permitted provided that the following conditions are met:
**
**     o Redistributions of source code must retain the above copyright notice, this list
**       of conditions and the following disclaimer.
**
**     o Redistributions in binary form must reproduce the above copyright notice, this
**       list of conditions and the following disclaimer in the documentation and/or
**       other materials provided with the distribution.
**
**     o Neither the name of the copyright holder nor the names of its
**       contributors may be used to endorse or promote products derived from this
**       software without specific prior written permission.
**
**     THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS" AND
**     ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED
**     WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE
**     DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE LIABLE FOR
**     ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES
**     (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES;
**     LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON
**     ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
**     (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS
**     SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
**
**
** ###################################################################
*/

/*==========================================================================*/
/* File containing the implementation of the board controls.                */
/*==========================================================================*/

/* Includes */

#include "sm.h"
#include "brd_sm.h"
#include "lmm.h"

/* Local defines */

/* PCAL6416A input signals */
#define PCAL6416A_INPUT_WIFI_WAKE        0U
#define PCAL6416A_INPUT_BT_WAKE          1U
#define PCAL6416A_INPUT_RTC_INT          2U
#define PCAL6416A_INPUT_IMU_INT          4U
#define PCAL6416A_INPUT_GPIO1            5U
#define PCAL6416A_INPUT_PD_INT           9U
#define PCAL6416A_INPUT_PCIE_WAKE        10U
#define PCAL6416A_INPUT_WWAN_WAKE        11U
#define PCAL6416A_INPUT_FG_INT           12U
#define PCAL6416A_INPUT_IO_LOAD_SW_FLT   13U
#define PCAL6416A_INPUT_HW_REV           14U

/* PCAL6416A output signals */
#define PCAL6416A_OUTPUT_IO_LOAD_SW_EN   3U

/* Local types */

/* Local variables */

/* Local functions */

static int32_t BRD_SM_ControlInputGet(uint32_t ctrlId, uint32_t *input);

/*--------------------------------------------------------------------------*/
/* Get control attributes                                                   */
/*--------------------------------------------------------------------------*/
int32_t BRD_SM_ControlAttributes(uint32_t ctrlId, bool *get, bool *set,
    bool *extGet, bool *extSet, bool *action, bool *notify)
{
    int32_t status = SM_ERR_SUCCESS;

    /* Check to see if ctrlId is within bounds*/
    if (ctrlId < SM_NUM_CTRL)
    {
        /* Check if device or board */
        if (ctrlId < DEV_SM_NUM_CTRL)
        {
            status = DEV_SM_ControlAttributes(ctrlId, get, set, extGet,
                extSet, action, notify);
        }
        else if (ctrlId == BRD_SM_CTRL_IO_LOAD_SW_EN)
        {
            *get = true;
            *set = true;
            *extGet = false;
            *extSet = false;
            *action = false;
            *notify = false;
        }
        else if (ctrlId == BRD_SM_CTRL_HW_REV)
        {
            *get = true;
            *set = false;
            *extGet = false;
            *extSet = false;
            *action = false;
            *notify = false;
        }
        else if (ctrlId < BRD_SM_CTRL_TEST)
        {
            *get = true;
            *set = false;
            *extGet = false;
            *extSet = false;
            *action = false;
            *notify = true;
        }
        else
        {
            *get = false;
            *set = false;
            *extGet = false;
            *extSet = false;
            *action = true;
            *notify = false;
        }
    }
    else
    {
        status = SM_ERR_NOT_FOUND;
    }

    /* Return status */
    return status;
}

/*--------------------------------------------------------------------------*/
/* Set a control value                                                      */
/*--------------------------------------------------------------------------*/
int32_t BRD_SM_ControlSet(uint32_t ctrlId, uint32_t numVal,
    const uint32_t *val)
{
    int32_t status = SM_ERR_SUCCESS;

    /* Check to see if ctrlId is within bounds*/
    if (ctrlId < SM_NUM_CTRL)
    {
        /* Check if device or board */
        if (ctrlId < DEV_SM_NUM_CTRL)
        {
            status = DEV_SM_ControlSet(ctrlId, numVal, val);
        }
        else if (ctrlId == BRD_SM_CTRL_IO_LOAD_SW_EN)
        {
            if ((numVal == 1U) && (val[0] <= 1U))
            {
                /* Drive expander output */
                status = BRD_SM_BusExpOutputSet((uint16_t) (val[0]
                    << PCAL6416A_OUTPUT_IO_LOAD_SW_EN),
                    BIT16(PCAL6416A_OUTPUT_IO_LOAD_SW_EN));
            }
            else
            {
                status = SM_ERR_INVALID_PARAMETERS;
            }
        }
        else
        {
            status = SM_ERR_NOT_SUPPORTED;
        }
    }
    else
    {
        status = SM_ERR_NOT_FOUND;
    }

    /* Return status */
    return status;
}

/*--------------------------------------------------------------------------*/
/* Get a control value                                                      */
/*--------------------------------------------------------------------------*/
int32_t BRD_SM_ControlGet(uint32_t ctrlId, uint32_t *numRtn, uint32_t *rtn)
{
    int32_t status = SM_ERR_SUCCESS;

    /* Default to no return */
    *numRtn = 0U;

    /* Check to see if ctrlId is within bounds */
    if (ctrlId < SM_NUM_CTRL)
    {
        /* Check if device or board */
        if (ctrlId < DEV_SM_NUM_CTRL)
        {
            status = DEV_SM_ControlGet(ctrlId, numRtn, rtn);
        }
        else if (ctrlId < BRD_SM_CTRL_TEST)
        {
            uint32_t input = PCAL6416A_OUTPUT_IO_LOAD_SW_EN;
            uint32_t mask = 0x1UL;
            uint16_t data;

            if (ctrlId == BRD_SM_CTRL_HW_REV)
            {
                input = PCAL6416A_INPUT_HW_REV;
                mask = 0x3UL;
            }
            else if (ctrlId != BRD_SM_CTRL_IO_LOAD_SW_EN)
            {
                status = BRD_SM_ControlInputGet(ctrlId, &input);
            }
            else
            {
                ; /* Intentional empty else */
            }

            /* Read expander data input */
            if (status == SM_ERR_SUCCESS)
            {
                if (PCAL6416A_InputGet(&g_pcal6416aDev, &data))
                {
                    *numRtn = 1U;
                    rtn[0] = (((uint32_t) data) >> input) & mask;
                }
                else
                {
                    status = SM_ERR_HARDWARE_ERROR;
                }
            }
        }
        else
        {
            status = SM_ERR_NOT_SUPPORTED;
        }
    }
    else
    {
        status = SM_ERR_NOT_FOUND;
    }

    /* Return status */
    return status;
}

/*--------------------------------------------------------------------------*/
/* Set an extended control value                                            */
/*--------------------------------------------------------------------------*/
int32_t BRD_SM_ControlExtSet(uint32_t ctrlId, uint32_t addr,
    uint32_t numVal, const uint32_t *val)
{
    int32_t status = SM_ERR_SUCCESS;

    /* Check to see if ctrlId is within bounds */
    if (ctrlId < SM_NUM_CTRL)
    {
        /* Check if device or board */
        if (ctrlId < DEV_SM_NUM_CTRL)
        {
            status = DEV_SM_ControlExtSet(ctrlId, addr, numVal, val);
        }
        else
        {
            status = SM_ERR_NOT_SUPPORTED;
        }
    }
    else
    {
        status = SM_ERR_NOT_FOUND;
    }

    /* Return status */
    return status;
}

/*--------------------------------------------------------------------------*/
/* Get an extended control value                                            */
/*--------------------------------------------------------------------------*/
int32_t BRD_SM_ControlExtGet(uint32_t ctrlId, uint32_t addr,
    uint32_t numRtn, uint32_t *rtn)
{
    int32_t status = SM_ERR_SUCCESS;

    /* Check to see if ctrlId is within bounds */
    if (ctrlId < SM_NUM_CTRL)
    {
        /* Check if device or board */
        if (ctrlId < DEV_SM_NUM_CTRL)
        {
            status = DEV_SM_ControlExtGet(ctrlId, addr, numRtn, rtn);
        }
        else
        {
            status = SM_ERR_NOT_SUPPORTED;
        }
    }
    else
    {
        status = SM_ERR_NOT_FOUND;
    }

    /* Return status */
    return status;
}

/*--------------------------------------------------------------------------*/
/* Do a control action                                                      */
/*--------------------------------------------------------------------------*/
int32_t BRD_SM_ControlAction(uint32_t ctrlId, uint32_t action,
    uint32_t numArg, const uint32_t *arg, uint32_t *numRtn, uint32_t *rtn)
{
    int32_t status = SM_ERR_SUCCESS;

    /* Default to no return */
    *numRtn = 0U;

    /* Check to see if ctrlId is within bounds */
    if (ctrlId < SM_NUM_CTRL)
    {
        /* Check if device or board */
        if (ctrlId < DEV_SM_NUM_CTRL)
        {
            status = DEV_SM_ControlAction(ctrlId, action, numArg, arg,
                numRtn, rtn);
        }
        else if (ctrlId == BRD_SM_CTRL_TEST)
        {
            /* Test response to a reported SM error */
            SM_Error(SM_ERR_GENERIC_ERROR);
        }
        else if (ctrlId == BRD_SM_CTRL_TEST_A)
        {
            for (uint32_t idx = 0U; idx < numArg; idx++)
            {
                rtn[idx] = arg[idx];
            }

            *numRtn = numArg;
        }
        else
        {
            status = SM_ERR_NOT_SUPPORTED;
        }
    }
    else
    {
        status = SM_ERR_NOT_FOUND;
    }

    /* Return status */
    return status;
}

/*--------------------------------------------------------------------------*/
/* Configure notification flags                                             */
/*--------------------------------------------------------------------------*/
int32_t BRD_SM_ControlFlagsSet(uint32_t ctrlId, uint32_t flags)
{
    int32_t status = SM_ERR_SUCCESS;

    /* Check if device or board */
    if (ctrlId < DEV_SM_NUM_CTRL)
    {
        status = DEV_SM_ControlFlagsSet(ctrlId, flags);
    }
    else
    {
        uint32_t input;
        uint32_t enb = (flags != 0U) ? 0U : 1U;

        status = BRD_SM_ControlInputGet(ctrlId, &input);

        if (status == SM_ERR_SUCCESS)
        {
            status = BRD_SM_BusExpMaskSet((uint16_t) (enb << input),
                BIT16(input));
        }
    }

    return status;
}

/*--------------------------------------------------------------------------*/
/* Control handler                                                          */
/*--------------------------------------------------------------------------*/
void BRD_SM_ControlHandler(uint16_t status, uint16_t val)
{
    uint32_t data = (uint32_t) val;

    /* Report changed expander inputs */
    for (uint32_t ctrlId = DEV_SM_NUM_CTRL; ctrlId < BRD_SM_CTRL_TEST;
        ctrlId++)
    {
        uint32_t input;

        if (BRD_SM_ControlInputGet(ctrlId, &input) == SM_ERR_SUCCESS)
        {
            if ((status & BIT16(input)) != 0U)
            {
                LMM_MiscControlEvent(ctrlId, ((data >> input) & 0x1U) + 1U);
            }
        }
    }
}

/*==========================================================================*/

/*--------------------------------------------------------------------------*/
/* Get the expander input for a board control                               */
/*--------------------------------------------------------------------------*/
static int32_t BRD_SM_ControlInputGet(uint32_t ctrlId, uint32_t *input)
{
    int32_t status = SM_ERR_SUCCESS;

    switch (ctrlId)
    {
        case BRD_SM_CTRL_WIFI_WAKE:
            *input = PCAL6416A_INPUT_WIFI_WAKE;
            break;
        case BRD_SM_CTRL_BT_WAKE:
            *input = PCAL6416A_INPUT_BT_WAKE;
            break;
        case BRD_SM_CTRL_IMU_INT:
            *input = PCAL6416A_INPUT_IMU_INT;
            break;
        case BRD_SM_CTRL_GPIO1:
            *input = PCAL6416A_INPUT_GPIO1;
            break;
        case BRD_SM_CTRL_PD_INT:
            *input = PCAL6416A_INPUT_PD_INT;
            break;
        case BRD_SM_CTRL_PCIE_WAKE:
            *input = PCAL6416A_INPUT_PCIE_WAKE;
            break;
        case BRD_SM_CTRL_WWAN_WAKE:
            *input = PCAL6416A_INPUT_WWAN_WAKE;
            break;
        case BRD_SM_CTRL_RTC_INT:
            *input = PCAL6416A_INPUT_RTC_INT;
            break;
        case BRD_SM_CTRL_FG_INT:
            *input = PCAL6416A_INPUT_FG_INT;
            break;
        case BRD_SM_CTRL_IO_LOAD_SW_FLT:
            *input = PCAL6416A_INPUT_IO_LOAD_SW_FLT;
            break;
        default:
            status = SM_ERR_NOT_FOUND;
            break;
    }

    /* Return status */
    return status;
}


/**
 * Copyright (C) 2015-2026 unfacd works
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU Affero General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU Affero General Public License for more details.
 *
 * You should have received a copy of the GNU Affero General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 */

#ifndef DATA_PROTOCOLS_H_
#define DATA_PROTOCOLS_H_

#include <ufsrv_core/protocol/protocol.h>

#include "protocol_sfu.h"
#include "protocol/rest/protocol_rest.h"
#include "protocol_index_enum.h" //SFU_PROTOCOL_INDEX et al

static Protocol ProtocolsRegistry[] = {
  [SFU_PROTOCOL_INDEX] = {
    .protocol_name      = "Sfu", .protocol_id = SFU_PROTOCOL_INDEX, .protocol_key = "sfu",
    /* Router threads are owned by SfuServerStart(); corelib runs no TCP style listener thread for this protocol. */
    .protocol_threadx   = NULL,
    .protocol_callbacks = {.protocol_init_callback = SfuProtocolInit, .protocol_stop_callback = SfuProtocolStop,},
    .post_handshake     = 0, .protocol_data = NULL,
    .protocol_controls  = {.is_enabled = 0, .client_of_recycler = 0, .msgqueue_subscriber = 0, .msgqueue_publisher = 0,},
  },
  [REST_PROTOCOL_INDEX] = {
    .protocol_name      = "Rest",
    .protocol_id        = REST_PROTOCOL_INDEX,
    .protocol_key       = "rest",
    .protocol_threadx   = NULL,
    .protocol_callbacks = {
      .protocol_init_callback = RestProtocolInit,
      .protocol_stop_callback = RestProtocolStop,
      .msg_callback = RestProtocolMsgCallback,
    },
    .post_handshake     = 0,
    .protocol_data      = NULL,
    .protocol_controls  = {
      .read_blocked_session    = 1,
      .read_inservice_session  = 0,
      .retain_session_on_error = 0,
      .abort_on_ioerror        = 1,
      .client_of_recycler      = 0,
      .cloudmsg_on_ioderror    = 0,
      .pub_session_transitions = 0,
      .msgqueue_subscriber     = 0,
      .msgqueue_publisher      = 0,
      .is_enabled              = 0,
    },
  },
  {0}
};

#define HOST_PROTOCOL_COUNT (sizeof(ProtocolsRegistry) / sizeof(ProtocolsRegistry[0]) - 1)

#endif /* DATA_PROTOCOLS_H_ */

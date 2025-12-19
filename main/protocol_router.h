#pragma once
#include "protocol_handler.h"
#include <stdbool.h>
#include <stddef.h>

bool protocol_route_and_reply(protocol_ctx_t* ctx,
                              protocol_src_t src,
                              const char* incoming_json,
                              size_t incoming_len, bool applied);

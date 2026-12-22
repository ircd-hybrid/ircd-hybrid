/*
 * SPDX-FileCopyrightText: 2024-2026 ircd-hybrid development team
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>

#include "io_string.h"
#include "module.h"

#include "client.h"
#include "ircd_hook.h"
#include "ircd_module.h"
#include "numeric.h"
#include "send.h"
#include "user_mode.h"

static struct UserMode secure_mode =
{
  .mode_char = 'z',
  .mode_flag = &USER_MODE_SECURE,
  .policy = USER_MODE_POLICY_INTERNAL_ONLY,
};

static hook_flow_t
user_register_local_defaults_hook(void *context)
{
  const ircd_hook_user_register_ctx *const ctx = context;
  if (client_has_tls(ctx->client))
    user_mode_set_mode(ctx->client, &secure_mode);

  return HOOK_FLOW_CONTINUE;
}

static hook_flow_t
who_send_hook(void *ctx_)
{
  ircd_hook_who_send_ctx *ctx = ctx_;
  if (user_mode_has_flag(ctx->target, USER_MODE_SECURE))
    if (ctx->modes_len < sizeof(ctx->modes) - 1)
      ctx->modes[ctx->modes_len++] = secure_mode.mode_char;

  return HOOK_FLOW_CONTINUE;
}

static hook_flow_t
whois_send_hook(void *ctx_)
{
  ircd_hook_whois_send_ctx *ctx = ctx_;
  if (!user_mode_has_flag(ctx->target, USER_MODE_SECURE))
    return HOOK_FLOW_CONTINUE;

  char buf[IRCD_BUFSIZE];
  if (string_is_empty(ctx->target->tls_cipher))
    strlcpy(buf, "is using a secure connection", sizeof(buf));
  else
    snprintf(buf, sizeof(buf), "is using a secure connection [%s]", ctx->target->tls_cipher);
  sendto_one_numeric(ctx->source, &me, RPL_WHOISSECURE, ctx->target->name, buf);

  if (!string_is_empty(ctx->target->tls_certfp))
    if (client_is_oper(ctx->source) || ctx->source == ctx->target)
      sendto_one_numeric(ctx->source, &me, RPL_WHOISCERTFP, ctx->target->name, ctx->target->tls_certfp);

  return HOOK_FLOW_CONTINUE;
}

static bool
init_handler(void *context, char *error_message, size_t error_message_size)
{
  if (!ircd_module_register_user_mode(&secure_mode, error_message, error_message_size))
    return false;

  hook_install(ircd_hook_user_register_local_defaults, user_register_local_defaults_hook, HOOK_PRIORITY_DEFAULT);
  hook_install(ircd_hook_who_send, who_send_hook, HOOK_PRIORITY_NORMAL);
  hook_install(ircd_hook_whois_send, whois_send_hook, HOOK_PRIORITY_NORMAL);

  return true;
}

static void
exit_handler(void *context)
{
  hook_uninstall(ircd_hook_user_register_local_defaults, user_register_local_defaults_hook);
  hook_uninstall(ircd_hook_who_send, who_send_hook);
  hook_uninstall(ircd_hook_whois_send, whois_send_hook);
  user_mode_unregister(&secure_mode);
}

const struct module_descriptor module_entry_v1 =
{
  .abi_version = MODULE_DESCRIPTOR_ABI_VERSION,
  .descriptor_size = sizeof(struct module_descriptor),
  .application_abi_version = IRCD_MODULE_ABI_VERSION,
  .name = "umode_secure",
  .init_handler = init_handler,
  .exit_handler = exit_handler
};

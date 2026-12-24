/**
 * @file deos_registry.c
 * @brief Pure ANSI C implementation of DEOS Message Handler Registry (v2.0)
 */

#include <deos/deos_registry.h>
#include <string.h>
#include <errno.h>

size_t deos_registry_sizeof(void)
{
    return sizeof(deos_registry_t);
}

int deos_registry_init(deos_registry_t *reg)
{
    if (!reg) {
        return -EINVAL;
    }

    memset(reg, 0, sizeof(*reg));
    return 0;
}

static int find_free_or_dup_slot(
    const deos_registry_t *reg,
    deos_node_id_t local_node,
    deos_message_class_t message_class,
    deos_service_id_t service,
    uint8_t command)
{
    int free_slot = -1;

    for (int i = 0; i < DEOS_MAX_REGISTRY_HANDLERS; i++) {
        if (!reg->entries[i].in_use) {
            if (free_slot == -1) {
                free_slot = i;
            }
        } else {
            if (reg->entries[i].local_node == local_node &&
                reg->entries[i].message_class == message_class &&
                reg->entries[i].service == service &&
                reg->entries[i].command == command) {
                return -EEXIST;
            }
        }
    }

    return (free_slot == -1) ? -ENOSPC : free_slot;
}

int deos_registry_register_for_node(
    deos_registry_t *reg,
    deos_node_id_t local_node,
    deos_message_class_t message_class,
    deos_service_id_t service,
    uint8_t command,
    deos_message_handler_t handler,
    void *user_data)
{
    if (!reg || !handler || local_node == DEOS_NODE_INVALID) {
        return -EINVAL;
    }

    int slot = find_free_or_dup_slot(reg, local_node, message_class, service, command);
    if (slot < 0) {
        return slot;
    }

    memset(&reg->entries[slot], 0, sizeof(reg->entries[slot]));
    reg->entries[slot].in_use        = true;
    reg->entries[slot].kind          = DEOS_HANDLER_RAW;
    reg->entries[slot].local_node    = local_node;
    reg->entries[slot].message_class = message_class;
    reg->entries[slot].service       = service;
    reg->entries[slot].command       = command;
    reg->entries[slot].fn.raw        = handler;
    reg->entries[slot].user_data     = user_data;
    reg->count++;

    return 0;
}

int deos_registry_register_telemetry_for_node(
    deos_registry_t *reg,
    deos_node_id_t local_node,
    deos_service_id_t service,
    uint8_t command,
    deos_telemetry_provider_t provider,
    void *user_data)
{
    if (!reg || !provider || local_node == DEOS_NODE_INVALID) {
        return -EINVAL;
    }

    int slot = find_free_or_dup_slot(reg, local_node, DEOS_CLASS_REQUEST, service, command);
    if (slot < 0) {
        return slot;
    }

    memset(&reg->entries[slot], 0, sizeof(reg->entries[slot]));
    reg->entries[slot].in_use        = true;
    reg->entries[slot].kind          = DEOS_HANDLER_TELEMETRY;
    reg->entries[slot].local_node    = local_node;
    reg->entries[slot].message_class = DEOS_CLASS_REQUEST;
    reg->entries[slot].service       = service;
    reg->entries[slot].command       = command;
    reg->entries[slot].fn.telemetry  = provider;
    reg->entries[slot].user_data     = user_data;
    reg->count++;

    return 0;
}

int deos_registry_register_command_for_node(
    deos_registry_t *reg,
    deos_node_id_t local_node,
    deos_service_id_t service,
    uint8_t command,
    deos_command_handler_t handler,
    void *user_data)
{
    if (!reg || !handler || local_node == DEOS_NODE_INVALID) {
        return -EINVAL;
    }

    int slot = find_free_or_dup_slot(reg, local_node, DEOS_CLASS_COMMAND, service, command);
    if (slot < 0) {
        return slot;
    }

    memset(&reg->entries[slot], 0, sizeof(reg->entries[slot]));
    reg->entries[slot].in_use        = true;
    reg->entries[slot].kind          = DEOS_HANDLER_COMMAND;
    reg->entries[slot].local_node    = local_node;
    reg->entries[slot].message_class = DEOS_CLASS_COMMAND;
    reg->entries[slot].service       = service;
    reg->entries[slot].command       = command;
    reg->entries[slot].fn.command    = handler;
    reg->entries[slot].user_data     = user_data;
    reg->count++;

    return 0;
}

int deos_registry_unregister(
    deos_registry_t *reg,
    deos_node_id_t local_node,
    deos_message_class_t message_class,
    deos_service_id_t service,
    uint8_t command)
{
    if (!reg) {
        return -EINVAL;
    }

    for (int i = 0; i < DEOS_MAX_REGISTRY_HANDLERS; i++) {
        if (reg->entries[i].in_use &&
            reg->entries[i].local_node == local_node &&
            reg->entries[i].message_class == message_class &&
            reg->entries[i].service == service &&
            reg->entries[i].command == command) {

            memset(&reg->entries[i], 0, sizeof(reg->entries[i]));
            if (reg->count > 0) {
                reg->count--;
            }
            return 0;
        }
    }

    return -ENOENT;
}

const deos_registry_entry_t *deos_registry_find_entry(
    const deos_registry_t *reg,
    deos_node_id_t local_node,
    deos_message_class_t message_class,
    deos_service_id_t service,
    uint8_t command)
{
    if (!reg) {
        return NULL;
    }

    const deos_registry_entry_t *wildcard_match = NULL;

    for (int i = 0; i < DEOS_MAX_REGISTRY_HANDLERS; i++) {
        if (!reg->entries[i].in_use ||
            reg->entries[i].message_class != message_class ||
            reg->entries[i].service != service ||
            reg->entries[i].command != command) {
            continue;
        }

        if (reg->entries[i].local_node == local_node) {
            return &reg->entries[i];
        }

        if (reg->entries[i].local_node == (deos_node_id_t)0xFF && !wildcard_match) {
            wildcard_match = &reg->entries[i];
        }
    }

    return wildcard_match;
}

deos_message_handler_t deos_registry_find(
    const deos_registry_t *reg,
    deos_node_id_t local_node,
    deos_message_class_t message_class,
    deos_service_id_t service,
    uint8_t command,
    void **out_user_data)
{
    const deos_registry_entry_t *entry =
        deos_registry_find_entry(reg, local_node, message_class, service, command);
    if (!entry || entry->kind != DEOS_HANDLER_RAW) {
        return NULL;
    }
    if (out_user_data) {
        *out_user_data = entry->user_data;
    }
    return entry->fn.raw;
}

int deos_registry_dispatch(
    const deos_registry_t *reg,
    const deos_message_t *msg)
{
    if (!reg || !msg) {
        return -EINVAL;
    }

    bool is_broadcast = (msg->destination == DEOS_NODE_GLOBAL_BROADCAST ||
                         msg->destination == DEOS_NODE_CAN_BROADCAST);

    if (is_broadcast) {
        int matched_count = 0;
        for (int i = 0; i < DEOS_MAX_REGISTRY_HANDLERS; i++) {
            if (!reg->entries[i].in_use) {
                continue;
            }
            if (reg->entries[i].message_class == msg->message_class &&
                reg->entries[i].service == msg->service &&
                reg->entries[i].command == msg->command &&
                reg->entries[i].kind == DEOS_HANDLER_RAW &&
                reg->entries[i].fn.raw != NULL) {
                reg->entries[i].fn.raw(msg, reg->entries[i].user_data);
                matched_count++;
            }
        }
        return matched_count;
    }

    const deos_registry_entry_t *entry =
        deos_registry_find_entry(reg, msg->destination, msg->message_class,
                                 msg->service, msg->command);
    if (entry && entry->kind == DEOS_HANDLER_RAW && entry->fn.raw != NULL) {
        entry->fn.raw(msg, entry->user_data);
        return 1;
    }

    return 0;
}

/**
 * @file deos_registry.h
 * @brief Portable Message Handler Registry for DEOS Protocol v2.0
 *
 * Provides a reentrant, deterministic, zero-allocation callback table supporting:
 *   - Raw handlers (SETPOINT, STATUS/EVENT/RESPONSE listeners, async handlers)
 *   - Compile-time typed Telemetry Providers (REQUEST -> RESPONSE, SUBSCRIBE -> STATUS)
 *   - Compile-time typed Transactional Command Handlers (unicast COMMAND -> RESPONSE)
 */

#ifndef DEOS_REGISTRY_H
#define DEOS_REGISTRY_H

#include <deos/deos_types.h>
#include <stdbool.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

#ifndef DEOS_MAX_REGISTRY_HANDLERS
#ifdef CONFIG_DEOS_MAX_HANDLERS
#define DEOS_MAX_REGISTRY_HANDLERS CONFIG_DEOS_MAX_HANDLERS
#else
#define DEOS_MAX_REGISTRY_HANDLERS 32
#endif
#endif

/**
 * @brief Registry entry representing a single registered command/telemetry handler.
 */
typedef struct {
    bool in_use;                         /**< Indicates if slot contains active callback */
    deos_handler_kind_t kind;            /**< RAW, TELEMETRY, or COMMAND */
    deos_node_id_t local_node;           /**< Target logical node ID (or 0xFF for wildcard) */
    deos_message_class_t message_class;  /**< Message class */
    deos_service_id_t service;           /**< Functional Service ID */
    uint8_t command;                     /**< Command ID */
    union {
        deos_message_handler_t    raw;
        deos_telemetry_provider_t telemetry;
        deos_command_handler_t    command;
    } fn;                                /**< Typed callback function pointer */
    void *user_data;                     /**< Context pointer (e.g. C++ class instance) */
} deos_registry_entry_t;

/**
 * @brief Reentrant handler registry instance.
 */
typedef struct deos_registry {
    deos_registry_entry_t entries[DEOS_MAX_REGISTRY_HANDLERS];
    size_t count;
} deos_registry_t;

size_t deos_registry_sizeof(void);

int deos_registry_init(deos_registry_t *reg);

int deos_registry_register_for_node(
    deos_registry_t *reg,
    deos_node_id_t local_node,
    deos_message_class_t message_class,
    deos_service_id_t service,
    uint8_t command,
    deos_message_handler_t handler,
    void *user_data);

int deos_registry_register_telemetry_for_node(
    deos_registry_t *reg,
    deos_node_id_t local_node,
    deos_service_id_t service,
    uint8_t command,
    deos_telemetry_provider_t provider,
    void *user_data);

int deos_registry_register_command_for_node(
    deos_registry_t *reg,
    deos_node_id_t local_node,
    deos_service_id_t service,
    uint8_t command,
    deos_command_handler_t handler,
    void *user_data);

int deos_registry_unregister(
    deos_registry_t *reg,
    deos_node_id_t local_node,
    deos_message_class_t message_class,
    deos_service_id_t service,
    uint8_t command);

const deos_registry_entry_t *deos_registry_find_entry(
    const deos_registry_t *reg,
    deos_node_id_t local_node,
    deos_message_class_t message_class,
    deos_service_id_t service,
    uint8_t command);

deos_message_handler_t deos_registry_find(
    const deos_registry_t *reg,
    deos_node_id_t local_node,
    deos_message_class_t message_class,
    deos_service_id_t service,
    uint8_t command,
    void **out_user_data);

int deos_registry_dispatch(
    const deos_registry_t *reg,
    const deos_message_t *msg);

#ifdef __cplusplus
}
#endif

#endif /* DEOS_REGISTRY_H */

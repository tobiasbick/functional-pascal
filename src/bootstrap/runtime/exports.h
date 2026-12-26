/* [Documentation](../../../docs/pascal/program-structure/runtime/runtime-abi.md) */

#ifndef FPAS_RUNTIME_EXPORTS_H
#define FPAS_RUNTIME_EXPORTS_H

/* The result precedes the parameters: void, address, bool, uint32, uint64, uint8. */
#define FPN_SOURCE_EXPORTS(X) \
    X(join, "uuu") \
    X(array_join, "uuu") \
    X(array_append_one, "uuub") \
    X(field_replace, "uuuu") \
    X(array_replace, "uuuu") \
    X(array_update, "uuuu") \
    X(bytes_slice, "uuuu") \
    X(array_slice, "uuuu") \
    X(utf8_bytes, "uu") \
    X(string_hash, "uu") \
    X(string_from_utf8, "uuuuu") \
    X(compare_values, "buudu") \
    X(contains, "buuu") \
    X(dict_get, "uuu") \
    X(dict_key, "uuu") \
    X(dict_replace, "uuuu") \
    X(dict_try_get, "uuu") \
    X(dict_remove, "uuu") \
    X(string, "uau") \
    X(platform, "u") \
    X(string_chr, "uu") \
    X(string_at, "uuu") \
    X(make, "uduauauu") \
    X(enum_value, "udu") \
    X(get, "uuu") \
    X(length, "uu") \
    X(tag, "du") \
    X(closure, "au") \
    X(push, "va") \
    X(pop, "vu") \
    X(drop, "va") \
    X(take, "uuu") \
    X(append_owned, "uaa") \
    X(place_root, "ua") \
    X(place_extend, "uuudb") \
    X(borrow_begin, "uua") \
    X(borrow_load, "uu") \
    X(check_borrow, "vu") \
    X(borrow_end, "vu") \
    X(borrow_store, "vuu") \
    X(check_root, "va") \
    X(number_op, "udduu") \
    X(number_convert, "uddu") \
    X(number_compare, "udduu") \
    X(enter, "vaaaau") \
    X(leave, "uub") \
    X(global_start, "vaaa") \
    X(start, "vua") \
    X(arguments, "u") \
    X(executable_path, "u") \
    X(set_exit_code, "vw") \
    X(finish, "vd") \
    X(fail_prefix, "vaa") \
    X(error, "va") \
    X(raise, "vudad") \
    X(symbol, "aaa") \
    X(raw_allocate, "au") \
    X(raw_free, "va") \
    X(raw_fail, "v") \
    X(use_runtime_hook, "vda") \
    X(runtime_service, "uuuuu") \
    X(get_object, "au") \
    X(poll, "v") \
    X(in_task, "b") \
    X(run_graph, "vaaau") \
    X(run_batch, "uuuu") \
    X(host_call, "udab") \
    X(debug_start, "v") \
    X(debug_tick, "va")

#endif

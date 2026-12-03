/*
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */

#include <cstring>

#include "gtest/gtest.h"
#include "wasm_export.h"

/*
 * (module
 *   (type $v (func))
 *   (type $i (func (result i32)))
 *   (import "env" "call_thrower" (func $call_thrower (type $v)))
 *   (tag $e (type $v))
 *   (func $thrower (export "thrower") (throw $e))
 *   (func $tail (export "tail") (return_call $call_thrower))
 *   (func (export "catcher") (result i32)
 *     (block
 *       (try_table (catch_all 0) (call $tail))
 *       (return (i32.const 0)))
 *     (i32.const 1)))
 */
static const uint8_t tail_import_wasm[] = {
    0x00, 0x61, 0x73, 0x6d, 0x01, 0x00, 0x00, 0x00,
    /* type */
    0x01, 0x08, 0x02, 0x60, 0x00, 0x00, 0x60, 0x00, 0x01, 0x7f,
    /* import */
    0x02, 0x14, 0x01, 0x03, 'e', 'n', 'v', 0x0c, 'c', 'a', 'l', 'l', '_', 't',
    'h', 'r', 'o', 'w', 'e', 'r', 0x00, 0x00,
    /* function */
    0x03, 0x04, 0x03, 0x00, 0x00, 0x01,
    /* tag */
    0x0d, 0x03, 0x01, 0x00, 0x00,
    /* export */
    0x07, 0x1c, 0x03, 0x07, 't', 'h', 'r', 'o', 'w', 'e', 'r', 0x00, 0x01, 0x04,
    't', 'a', 'i', 'l', 0x00, 0x02, 0x07, 'c', 'a', 't', 'c', 'h', 'e', 'r',
    0x00, 0x03,
    /* code */
    0x0a, 0x1e, 0x03,
    /* thrower */
    0x04, 0x00, 0x08, 0x00, 0x0b,
    /* tail */
    0x04, 0x00, 0x12, 0x00, 0x0b,
    /* catcher */
    0x12, 0x00, 0x02, 0x40, 0x1f, 0x40, 0x01, 0x02, 0x00, 0x10, 0x02, 0x0b,
    0x41, 0x00, 0x0f, 0x0b, 0x41, 0x01, 0x0b
};

/* Calls back into wasm, which throws: the exception stays uncaught and
   passes through this native function. */
static void
call_thrower(wasm_exec_env_t exec_env)
{
    wasm_module_inst_t inst = wasm_runtime_get_module_inst(exec_env);
    wasm_function_inst_t func = wasm_runtime_lookup_function(inst, "thrower");

    wasm_runtime_call_wasm(exec_env, func, 0, NULL);
}

static NativeSymbol native_symbols[] = {
    { "call_thrower", (void *)call_thrower, "()", NULL }
};

class ExceptionHandlingSpecTest : public testing::Test
{
  protected:
    void SetUp() override
    {
        ASSERT_TRUE(wasm_runtime_init());
        ASSERT_TRUE(wasm_runtime_register_natives("env", native_symbols, 1));

        /* the loader may modify the buffer */
        memcpy(buf, tail_import_wasm, sizeof(tail_import_wasm));
        module = wasm_runtime_load(buf, sizeof(tail_import_wasm), error_buf,
                                   sizeof(error_buf));
        ASSERT_NE(module, nullptr) << error_buf;
        inst = wasm_runtime_instantiate(module, 16 * 1024, 0, error_buf,
                                        sizeof(error_buf));
        ASSERT_NE(inst, nullptr) << error_buf;
        exec_env = wasm_runtime_create_exec_env(inst, 16 * 1024);
        ASSERT_NE(exec_env, nullptr);
    }

    void TearDown() override
    {
        if (exec_env)
            wasm_runtime_destroy_exec_env(exec_env);
        if (inst)
            wasm_runtime_deinstantiate(inst);
        if (module)
            wasm_runtime_unload(module);
        wasm_runtime_destroy();
    }

    bool call(const char *name, uint32_t *argv)
    {
        wasm_function_inst_t func = wasm_runtime_lookup_function(inst, name);
        return func && wasm_runtime_call_wasm(exec_env, func, 0, argv);
    }

    uint8_t buf[sizeof(tail_import_wasm)];
    char error_buf[128] = { 0 };
    wasm_module_t module = nullptr;
    wasm_module_inst_t inst = nullptr;
    wasm_exec_env_t exec_env = nullptr;
};

/* The tail-calling function was called from native, so no wasm frame is left
   to unwind when the exception comes back from the import. */
TEST_F(ExceptionHandlingSpecTest, tail_called_import_throws_to_host)
{
    uint32_t argv[1] = { 0 };

    ASSERT_FALSE(call("tail", argv));
    ASSERT_STREQ(wasm_runtime_get_exception(inst),
                 "Exception: uncaught wasm exception");
}

TEST_F(ExceptionHandlingSpecTest, tail_called_import_throws_to_wasm_caller)
{
    uint32_t argv[1] = { 0 };

    ASSERT_TRUE(call("catcher", argv)) << wasm_runtime_get_exception(inst);
    ASSERT_EQ(argv[0], 1u);
}

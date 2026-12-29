/*
 * This file is part of the MicroPython project, http://micropython.org/
 *
 * SPDX-License-Identifier: MIT
 */

// ch32 module: access to the filesystem area of the internal flash.

#include <string.h>

#include "py/mperrno.h"
#include "py/mphal.h"
#include "py/runtime.h"
#include "extmod/vfs.h"

extern uint8_t _fs_start, _fs_size;
#define FS_START ((uint32_t)&_fs_start)
#define FS_SIZE  ((uint32_t)&_fs_size)

// Erase unit seen by the filesystem: 4 flash pages.
#define BLOCK_SIZE (1024)

typedef struct _ch32_flash_obj_t {
    mp_obj_base_t base;
} ch32_flash_obj_t;

static const mp_obj_type_t ch32_flash_type;
static const ch32_flash_obj_t ch32_flash_obj = { { &ch32_flash_type } };

static mp_obj_t ch32_flash_make_new(const mp_obj_type_t *type, size_t n_args, size_t n_kw, const mp_obj_t *args) {
    mp_arg_check_num(n_args, n_kw, 0, 0, false);
    return MP_OBJ_FROM_PTR(&ch32_flash_obj);
}

static uint32_t flash_range(const mp_obj_t *args, size_t n_args, size_t len) {
    uint32_t block = mp_obj_get_int(args[1]);
    uint32_t offset = n_args == 4 ? mp_obj_get_int(args[3]) : 0;
    if (block >= FS_SIZE / BLOCK_SIZE || offset > FS_SIZE || len > FS_SIZE
        || block * BLOCK_SIZE + offset + len > FS_SIZE) {
        mp_raise_OSError(MP_EINVAL);
    }
    return FS_START + block * BLOCK_SIZE + offset;
}

static void check_flash(int ret) {
    if (ret != 0) {
        mp_raise_OSError(-ret);
    }
}

// readblocks(block, buf[, offset])
static mp_obj_t ch32_flash_readblocks(size_t n_args, const mp_obj_t *args) {
    mp_buffer_info_t buf;
    mp_get_buffer_raise(args[2], &buf, MP_BUFFER_WRITE);
    memcpy(buf.buf, (const void *)flash_range(args, n_args, buf.len), buf.len);
    return mp_const_none;
}
static MP_DEFINE_CONST_FUN_OBJ_VAR_BETWEEN(ch32_flash_readblocks_obj, 3, 4, ch32_flash_readblocks);

// writeblocks(block, buf[, offset]): without offset, the blocks are erased first
static mp_obj_t ch32_flash_writeblocks(size_t n_args, const mp_obj_t *args) {
    mp_buffer_info_t buf;
    mp_get_buffer_raise(args[2], &buf, MP_BUFFER_READ);
    uint32_t addr = flash_range(args, n_args, buf.len);
    if ((addr | buf.len) & 1) {
        mp_raise_OSError(MP_EINVAL);
    }
    if (n_args == 3) {
        if (buf.len % BLOCK_SIZE) {
            mp_raise_OSError(MP_EINVAL);
        }
        check_flash(ch32_flash_erase(addr, buf.len));
    }
    check_flash(ch32_flash_write(addr, buf.buf, buf.len));
    return mp_const_none;
}
static MP_DEFINE_CONST_FUN_OBJ_VAR_BETWEEN(ch32_flash_writeblocks_obj, 3, 4, ch32_flash_writeblocks);

static mp_obj_t ch32_flash_ioctl(mp_obj_t self_in, mp_obj_t cmd_in, mp_obj_t arg_in) {
    switch (mp_obj_get_int(cmd_in)) {
        case MP_BLOCKDEV_IOCTL_BLOCK_COUNT:
            return MP_OBJ_NEW_SMALL_INT(FS_SIZE / BLOCK_SIZE);
        case MP_BLOCKDEV_IOCTL_BLOCK_SIZE:
            return MP_OBJ_NEW_SMALL_INT(BLOCK_SIZE);
        case MP_BLOCKDEV_IOCTL_BLOCK_ERASE: {
            mp_obj_t args[2] = { self_in, arg_in };
            return MP_OBJ_NEW_SMALL_INT(ch32_flash_erase(flash_range(args, 2, BLOCK_SIZE), BLOCK_SIZE));
        }
        case MP_BLOCKDEV_IOCTL_INIT:
        case MP_BLOCKDEV_IOCTL_DEINIT:
        case MP_BLOCKDEV_IOCTL_SYNC:
            return MP_OBJ_NEW_SMALL_INT(0);
        default:
            return mp_const_none;
    }
}
static MP_DEFINE_CONST_FUN_OBJ_3(ch32_flash_ioctl_obj, ch32_flash_ioctl);

static const mp_rom_map_elem_t ch32_flash_locals_dict_table[] = {
    { MP_ROM_QSTR(MP_QSTR_readblocks), MP_ROM_PTR(&ch32_flash_readblocks_obj) },
    { MP_ROM_QSTR(MP_QSTR_writeblocks), MP_ROM_PTR(&ch32_flash_writeblocks_obj) },
    { MP_ROM_QSTR(MP_QSTR_ioctl), MP_ROM_PTR(&ch32_flash_ioctl_obj) },
};
static MP_DEFINE_CONST_DICT(ch32_flash_locals_dict, ch32_flash_locals_dict_table);

static MP_DEFINE_CONST_OBJ_TYPE(
    ch32_flash_type,
    MP_QSTR_Flash,
    MP_TYPE_FLAG_NONE,
    make_new, ch32_flash_make_new,
    locals_dict, &ch32_flash_locals_dict
    );

static const mp_rom_map_elem_t ch32_module_globals_table[] = {
    { MP_ROM_QSTR(MP_QSTR___name__), MP_ROM_QSTR(MP_QSTR_ch32) },
    { MP_ROM_QSTR(MP_QSTR_Flash), MP_ROM_PTR(&ch32_flash_type) },
};
static MP_DEFINE_CONST_DICT(ch32_module_globals, ch32_module_globals_table);

const mp_obj_module_t mp_module_ch32 = {
    .base = { &mp_type_module },
    .globals = (mp_obj_dict_t *)&ch32_module_globals,
};

MP_REGISTER_MODULE(MP_QSTR_ch32, mp_module_ch32);

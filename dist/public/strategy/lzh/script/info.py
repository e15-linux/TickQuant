
import sys

import threading
import functools

import ffi_helper
import ffi_glue
import ffi_e15_c
import ffi_e15_cxx
import ffi_db
import ffi_strategy


from ffi_helper import ffi

glue = ffi_helper.cast_int_to_ptr(glue_api_ptr,"E15_script_glue*")
glue.e15.sys.Printf(0,ffi.from_buffer(b"API Type = %s\n"),glue.api.base.Type)

# 创建包装器实例
wrapper = ffi_helper.CallbackWrapper()

info = glue.data.strategy

glue.e15.cxx.str.api.Sprintf(info.name,ffi.from_buffer(b"%s"),ffi.from_buffer( ("Python 因子学习").encode('utf-8') ) )

glue.e15.cxx.str.api.Sprintf(info.desc,ffi.from_buffer(b"%s"), ffi.from_buffer( ("滚动因子,预测5秒内价格波动").encode('utf-8') ) )

info.level_cnt = 1



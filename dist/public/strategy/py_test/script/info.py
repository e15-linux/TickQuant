
import sys

import threading
import functools

import ffi_helper
import ffi_glue
import ffi_e15_c
import ffi_e15_cxx
from ffi_strategy import ffi

#from ffi_helper import ffi

glue = ffi_helper.cast_int_to_ptr(glue_api_ptr,"E15_script_glue*")
glue.e15.sys.Printf(0,ffi.from_buffer(b"API Type = %s\n"),glue.api.base.Type)

# 创建包装器实例
wrapper = ffi_helper.CallbackWrapper()

info = glue.data.strategy

glue.e15.cxx.str.api.Sprintf(info.name,ffi.from_buffer(b"%s"),ffi.from_buffer( ("螺纹趋势抄底").encode('utf-8') ) )

glue.e15.cxx.str.api.Sprintf(info.desc,ffi.from_buffer(b"%s"), ffi.from_buffer( ("根据开盘价与5分钟、25分钟周期的60均线关系确定趋势方向，在1分钟周期上回归点开仓").encode('utf-8') ) )

type_cnt = info.api.TypeCount(info.dia_map,0)
info.level_cnt = 0

for i in range(type_cnt) :
    dia = info.api.PeekType(info.dia_map,i+1,0)
    l = glue.e15.cxx.value.api.InsertAt(info.levels ,dia.type_index)
    glue.e15.cxx.value.api.SetFmt(l,b"%d%s",ffi.cast("int",dia.param), dia.name)
    info.level_cnt = info.level_cnt + 1


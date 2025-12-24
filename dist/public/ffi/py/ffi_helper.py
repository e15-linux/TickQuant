
import threading
import cffi

# 创建全局FFI对象
# if 'ffi' in locals():
#     pass
# else:

ffi = cffi.FFI()

ffi.cdef("""

typedef void * E15_object;
typedef struct E15_string E15_string;
typedef struct E15_string_array E15_string_array;
typedef struct E15_key E15_key;
typedef struct E15_date E15_date;
typedef struct E15_value E15_value;
typedef struct E15_value_table E15_value_table;
typedef struct E15_ini E15_ini;
typedef struct E15_queue_item E15_queue_item;
typedef struct E15_queue E15_queue;
typedef struct E15_zip E15_zip;
typedef struct E15_dispatch E15_dispatch;

//小写的应用在
typedef struct E15_id
{
	union
	{
		struct
		{
			unsigned int h;//对象的id(高位)
			unsigned int l;//对象的id(低位)
		};
		long long id;
		void * ptr;
	};
} E15_id;

typedef struct E15_id E15_Id;

""", packed=True)

# 可以在这里定义一些通用的辅助函数
def cast_ptr_to_int(ptr):
    return int(ffi.cast("uintptr_t", ptr))

def cast_int_to_ptr(addr, type_str):
    return ffi.cast(type_str, addr)

class CallbackWrapper:
    def __init__(self):
        self.callbacks = {}
        self._lock = threading.Lock()
        
    def wrap_callback(self, python_func, callback_type):
        """将Python函数包装为CFFI回调"""
        @ffi.callback(callback_type)
        def wrapped(*args):
            try:
                return python_func(*args)
            except Exception as e:
                print(f"回调错误: {e}")
                return 0  # 或其他适当的默认值
                
        # 保持引用以防止垃圾回收
        with self._lock:
            self.callbacks[python_func] = wrapped
            
        return wrapped


from typing import Generator, Iterator,Callable, Any
from contextlib import contextmanager

class ThreadLocalGenerator:
    """线程独立的生成器包装类"""
    
    def __init__(self, generator_func):
        self.generator_func = generator_func
        self.local = threading.local()
        self._lock = threading.Lock()
        self._active_generators = set()  # 跟踪活动的生成器
    
    def __iter__(self) -> Iterator:
        if not hasattr(self.local, 'generator'):
            with self._lock:
                self.local.generator = self.generator_func()
                self._active_generators.add(threading.current_thread().ident)
        return self
    
    def __next__(self) -> Any:
        if not hasattr(self.local, 'generator'):
            self.__iter__()
        try:
            return next(self.local.generator)
        except StopIteration:
            with self._lock:
                self._active_generators.discard(threading.current_thread().ident)
            raise
    
    @contextmanager
    def get_generator(self):
        """上下文管理器方式获取生成器"""
        try:
            yield self.__iter__()
        finally:
            self.close_current()
    
    def close_current(self):
        """关闭当前线程的生成器"""
        if hasattr(self.local, 'generator'):
            try:
                self.local.generator.close()
            except Exception as e:
                logging.error(f"关闭生成器错误: {e}")
            finally:
                delattr(self.local, 'generator')
                with self._lock:
                    self._active_generators.discard(threading.current_thread().ident)
    
    def close_all(self):
        """关闭所有活动的生成器"""
        with self._lock:
            active_threads = list(self._active_generators)
        for thread_id in active_threads:
            self.close_current()
    
    @property
    def active_count(self) -> int:
        """获取活动生成器数量"""
        with self._lock:
            return len(self._active_generators)
        


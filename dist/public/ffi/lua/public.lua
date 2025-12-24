-- class with __call and __gc
---comment
---@param name any      类名
---@param super any     父类
---@param call any      构造函数
---@param gc any        析构函数
---@return any          
function class(name, super, call, gc)
    local cls = {
        __super = super,
        __cname = name,
    }

    if not call then
        cls.ctor = function(self, ...) end
    else
        cls.ctor = call
    end

    if not gc then
        cls.dtor = function(self, ...) end
    else
        cls.dtor = gc
    end

    cls.__meta = {__index = cls}
    cls.new = function(...)
        local obj = setmetatable({}, cls.__meta)
        local parents = {}
        local item = obj
        while item.__super ~= nil do
            table.insert(parents,item.__super)
            item = item.__super
        end
        table.insert(parents,obj)
        for _,item in ipairs(parents) do
            for k,v in pairs(getmetatable(item)) do
                if cls.__meta[k] == nil then
                    cls.__meta[k] = v
                end
            end
            item:ctor(...)
        end
        return obj 
    end
    cls.delete = function(...)
        local obj = setmetatable({}, cls.__meta)
        local item = obj
        while item ~= nil do
            item:dtor(...)
            item = item.__super
        end
        return obj
    end
    cls.super = function (...)
        return cls.__super
    end

    setmetatable(cls, {__index = super,
        __call = function(self, ...) return self.new(...) end,
        __gc = function(self, ...) return self.delete(...) end}
    )

    return cls
end

-- try-catch-finally
---comment
---@param arg any try{function,['catch'] = function,['finally'] = function}
---@return any 
function try(arg)
    assert(arg[1])
    local catch,finally = arg['catch'],arg['finally']
    local ok,err = pcall(arg[1])

    local ret = false
    if not ok and catch then
        ret = catch(err)
    end

    if finally then
        ret = finally(ok,err)
    end
    return ret and 1 or 0
end


-- LuaJ: Apps/LuaJ hallo.lua
print("Hallo aus Lua auf dem Amiga!")
local a, b = 0, 1
for i = 1, 15 do io.write(a, " ") a, b = b, a + b end
print()

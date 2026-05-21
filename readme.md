# FieldObf

基于 c++ 20 的单头文件字段加密

# 特点

constexpr编译期计算 重载大部分操作可以像原始数值类型一样使用(注: 像printf这样的必须先转换类型才能传入) 支持指针

# 例子

'''cpp
Field<int, Op<Key, Op<Key, Op<Key>>>> field;

此后使用此变量或字段会自动内联加密和解密
'''
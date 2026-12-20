# kalg

`kalg` 是 k* 生态里的基础数据结构库：侵入式链表、红黑树、hash 表、动态
数组、环形缓冲区、bitmap 和二叉堆。它只依赖 `ktypes`，**不依赖 `km`、`kt`
或任何调度器**。

当前版本：**0.1.0**（contract `kalg-1`）。

## 定位

`kalg` 的核心原则是把三件事分开：

```text
kalg             数据结构与算法
host allocator   可选的内存分配器，由调用者提供
host lock        可选的同步，由调用者在容器外使用
```

因此：

- 侵入式容器（`slist`、`hlist`、`rbtree`）**不分配内存**；
- `vec`、`ring`、`bitset`、`heap`、`hash` 既支持 caller 提供的固定存储，
  也支持可选的 `struct kalg_allocator` 动态扩容；
- `kalg` 不持有锁，也不认识 `kt`；如果分配器需要锁，由分配器自己实现；
- 所有可能分配内存的 API 都是可失败的，不会 panic/abort；
- 容器不是线程安全的。

## 内容

| 模块 | 内容 | 分配方式 |
|---|---|---|
| `slice` | 可变/只读字节视图 | 无 |
| `slist` | 侵入式单链表 | 无 |
| `hlist` | 侵入式哈希桶链表，支持 O(1) 删除 | 无 |
| `rbtree` | 侵入式红黑树，支持 find/insert/erase/迭代 | 无 |
| `vec` | 动态数组 | 固定 buffer 或 optional allocator |
| `ring` | 环形缓冲区 | 固定 buffer 或 optional allocator |
| `bitset` | 固定/动态 bitmap | 固定 words 或 optional allocator |
| `heap` | 二叉最小堆 | 固定 buffer 或 optional allocator |
| `hash` | 链式 hash，侵入式节点 | 固定 bucket 或 optional allocator |

## 依赖

```text
ktypes <- kalg
```

`kalg` 不知道 `km`、`kt`、`kproc`、`ks` 或 `kfs`。动态容器通过
`kalg_allocator` 获取内存，锁由使用方或分配器实现负责。

## Allocator 接口

```c
struct kalg_allocator {
    void *ctx;
    void *(*alloc)(void *ctx, size_t size, size_t align);
    void (*free)(void *ctx, void *ptr, size_t size, size_t align);
};
```

- `alloc == NULL` 或参数非法：容器使用固定存储，无法扩容时返回错误；
- `alloc != NULL`：容器持有该结构的一份拷贝，不依赖全局 allocator；
- `free` 同时收到 `size` 和 `align`，便于 slab/arena 实现；
- `kalg` 不提供 `realloc` 强依赖，扩容采用 alloc + copy + free；
- 分配器的锁、睡眠语义和上下文约束由分配器实现负责。

## 固定容量与动态扩容

动态容器有两种初始化方式：

```c
/* 动态：使用 allocator */
kalg_status_t kalg_vec_init(&vec, sizeof(item), _Alignof(item), &alloc);

/* 固定：使用 caller 提供的存储，不能扩容 */
kalg_status_t kalg_vec_init_buffer(&vec, sizeof(item), _Alignof(item),
                                   storage, capacity);
```

固定模式不拥有 `storage`，`kalg_*_destroy` 不会释放它。动态模式由
`kalg_*_destroy` 释放内部 buffer。

`kalg_vec`/`kalg_ring`/`kalg_heap` 的 `push` 可能分配，`*_unchecked` 版本
不分配；`kalg_hash_insert` 可能在 bucket 增长时分配，可以在加锁前调用
`kalg_hash_reserve` 预分配。`kalg_bitset_reserve` 同样可以预分配。

## 锁与临界区

`kalg` 不内置锁。推荐把预分配和临界区拆开：

```c
/* 可能在锁外分配，允许睡眠 */
kalg_vec_reserve(&vec, new_capacity);

kt_spinlock_acquire(&lock);
kalg_vec_push_unchecked(&vec, &item);
kt_spinlock_release(&lock);
```

不要在持有 container spinlock 时调用可能睡眠的 allocator。`kalg` 本身不
会调用 `kt`；如果项目需要 `kt` 包装，应该放在调用方或单独的 adapter 中。

## 各容器要点

### slice

```c
struct kalg_slice { uint8_t *data; size_t len; };      /* len 是字节数 */
struct kalg_cslice { const uint8_t *data; size_t len; };
```

提供 `make`、`const`、`empty`、`sub`。它只是视图，不拥有内存。

### slist / hlist

侵入式节点嵌入用户对象：

```c
struct item {
    int value;
    struct kalg_hlist_node node;
};
```

`hlist` 的 `pprev` 支持 O(1) 删除；`hash` 的 bucket 使用
`struct kalg_hlist_head`。

### rbtree

节点：`struct kalg_rb_node`。比较器返回 `<0/0/>0`。允许重复 key；删除时用
明确的 node 指针。树结构内部含 sentinel，**初始化后不能复制或移动**
`struct kalg_rbtree`。

### vec

元素按字节存储，container 不负责元素内部资源的析构。需要使用析构回调
时，由上层在移除元素后自行处理。`kalg_vec_remove_swap()` 用最后一个元素
填补被删除位置，不分配内存。

### ring

容量可以是任意值，不要求 2 的幂。支持 `push_front/back`、`pop_front/back`、
`reserve` 和按逻辑索引访问。

### bitset

以 `uint64_t` words 存储，支持 `set/clear/test`、`find_first_set/clear`、
`count` 和 `reserve`。当前不提供原子操作；原子 bitmap 应由独立的
`katomic` 或架构相关库实现。

### heap

二叉最小堆。`compare(a, b, ctx) < 0` 表示 `a` 优先级更高（更小）。

### hash

- 节点嵌入用户对象；只有 bucket 数组需要分配；
- bucket 数量动态增长，负载因子阈值约为 0.75；
- 插入时检查重复 key，重复返回 `KALG_ERR_DUPLICATE`；
- key 在节点位于表中时不能改变；
- 删除使用 `node->hash` 定位 bucket，并验证 node 指针；
- `kalg_hash_init_buffer` 使用固定 bucket 数组，不能扩容。

## 状态码

```c
KALG_OK
KALG_ERR_INVALID
KALG_ERR_NOMEM
KALG_ERR_FULL
KALG_ERR_DUPLICATE
KALG_ERR_NOT_FOUND
KALG_ERR_OVERFLOW
```

固定容量不足通常返回 `KALG_ERR_FULL`；allocator 失败返回
`KALG_ERR_NOMEM`；容量乘法溢出返回 `KALG_ERR_OVERFLOW`。

## 构建与测试

需要 C 编译器、`make` 和同级的 `ktypes` 仓库：

```sh
make              # 构建并运行 host 测试
make lib          # build/libkalg.a
make single-header
make check-single-header
make test-all
```

测试覆盖固定/动态模式、扩容、OOM 注入、RB tree/hash 删除与迭代、heap 顺序
和 bitmap 边界。

## 单头使用

`kalg` 也以 STB 风格单头发布：

```c
/* 一个 translation unit */
#define KALG_IMPLEMENTATION
#include "kalg.h"

/* 其他 translation unit */
#include "kalg.h"
```

单头由 `tools/amalgamate.py` 从 `include/kalg/` 和 `kernel/` 生成，位于
`build/single-header/kalg.h`，不要直接编辑生成文件。

## kpm package

`kpackage.toml` 只依赖 `ktypes`。实现由 package-owned source
`kpm/kalg_impl.c` 编译，消费方只需要 `[build] sources` 由 kpm 自动处理，
不需要手写 `KALG_IMPLEMENTATION`。

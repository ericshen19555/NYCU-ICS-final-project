# API 設計、決定資料結構

(samsung note 的圖整理一下)

# makefile

- `-Isrc`
- `-D_GNU_SOURCE`

# gperf hashing

# data_struct: 單純想練習寫寫看泛型結構

## 理論設計
- trie vs hashmap
- end sentinel + cycle(-> get begin, less edge case)
- splice 複雜度 trade off: O(1) splice + lazy 計算長度 / O(k) splice + O(n)
- map 儲存 shfit: reserve hot path, 小心 >> 64 UB
- min_cap bit manipulation tech: min bucket size, 2 << (63-x) vs 1 << (64-x)
- 開放/封閉 尋址
- one/multi linked list
- 空 buckets 存下一個/存 NULL
- capacity: prime vs 2^k -> (好位元運算)
- 維護 capacity: 負載因子選擇(好位元運算)、分成 3 funcs
- rehash: 使用 splice 最少化 malloc
- + salt ? 編譯期 / runtime
- emplace call back
- heap: 需要 swap 怎辦 -> xor? buf?

## 記憶體
- MACRO vs 好好寫
- `void *` vs `uint8_t` vs `char *`
- `_Alignas(max_align_t) uint8_t data[];` runtime inline memory, sentinel 無開銷
- 記憶體對齊
- 小 elem_size 優化
- goto cleanup

## API
- 隱藏實作，不讓 malloc，只允許前向宣告 function call
- 傳入 unused 參數 (map_list_node_key/val)
- 何處用 Entry/ListNode -> 盡可能解耦？分清楚內外？
- static: (map_[list_node/entry]_key/val), 擺放順序(近優先 很多再分層)
- const 要加在哪裡(para/return/local)(const * const ptr 過度設計)、強制轉型
- 記憶體所有權
- free_fn -> ctx = 過度設計 -> map 自己管理記憶體
- 不相信使用者的 function: hash --[xor addr, xor shift, mul fib]-> idx, if != NULL: free_fn
- insert 不應該預設會新增點 應該 not found 才 reserve 並且**重新找因為指標失效**
- free 特判 NULL, free 完應該 ptr = NULL (不在 free 裡面做？因為 c 沒有引用，需要噁心 void **ptr + 強制轉型)
- 初始化 buckets 為 NULL 為何(最小化 overhead)、需要考慮哪些狀態 edge case (map_find_slot 特判 early return)
- map 當 set 用要注意 val elem_size = 0 時的 UB
- erase(val)/erase(entry) return type 比較
- def 一個空的 struct MapEntry 幹啥
- assign 覆蓋 val 時 key 是否也該覆蓋？(key_equal 但字面可能不一樣)
- rehash/reserve 應該當 size 還是 cap
- resize 啥時該改成 new size: 先改再縮、先擴再改

## debug & test
- 覆蓋 val 的時候要 free 舊的不然會 leak
- assert 意義
- coverage

# naming

## types
- struct / function / var

## 變數

- 縮寫 (promotion -> promo)
- 對齊 (product -> prod = cart)
- 一致性 (item -> prod)

## functions

- prefix: c 沒有 namespace 只能用 prefix 分；prefix 而非 suffix 是為了 auto complete
- free/new 為何當前綴
- static 是否要有 prefix

# 錯誤處理

- prefix
- string const in c ?
- FUCKING: 為何使用 macro
- ERRING
- 一層一層往上丟 -> 設計 return status (bool/int/enum/ptr*/errno)
- 應該我來處理 還是丟進 sub func 處理
- NULL_then_fuck / strlcpy_overflow_then_fuck: naming(後者), 擺放位置(前者 read-only, 後者有動作)
- 共通的 enum Result (in error.h) ? -> OK / FUCK / ERR 為專案共通語言、內層已經處理完錯誤訊息 外層不應需要枚舉具體錯誤 而是根據錯誤類型 FUCK / ERR 決定往上丟的方式

# 檔案架構

- main 為何這麼短
- command loop
- read stock file 要放哪裡 -> batch, prod 循環引用 -> 給 store 全局統領

# 業務邏輯

- static global var (why bad) -> multi instances
- promo ctx (只有一個 bool 為何隱藏實作) / next batch id (一樣只有 size_t 但為何公開)
- carts, pords map: [pid* vs prod*]
  - `id*`: find by pid 語法簡潔；carts iterate pid* keys 需要多一次 find_prod(pid) 得到 prod*
  - `prod*`: find by pid 需要把 query pid 包裝成 Prod* 才能丟進 hash 查，但優化後 overhead = 0；carts iterate pid* keys 變成單純 memory shift 的操作。
    - 包裝成 Prod *
    - 複製字串: overhead 不大但仍是 O(n)，雖然 hash 也是就是了而且是瓶頸ww
    - memory offset: formal UB，但正常來講都應該 work (container_of 語法)
  - 記憶體所有權: 在此 case 下兩者一致，因為 carts 都只是 borrow 而已，僅 prods 有 prod 的所有權。
  - *UPDATE: 根本不用這麼複雜，用 container_of 就能直接從 pid 找回 Prod
- cart sort pid
  - 偷 linked list 來 inplace sort
    - 零記憶體配置
    - 改 map.h 提供接口
    - 強制轉型 打孔
    - 強耦合: 把黑魔法寫成 function, 控制危害
    - 邏輯耦合 -> 得先把依賴 map 邏輯的算好，失去 early return 紅利
    - 實作: 強制轉型 vs (unsigned char)+offsetof(struct, member) + memcpy
  - 好好複製
    - 架構簡潔清楚
    - O(n) 配置記憶體
    - 無聊 額外開銷多
- batch *: new in store, free in prod -> 記憶體所有權轉移
- refactor: command 負責 IO (check(function call) before IO 取代 直接業務邏輯的 early return), store 負責全局轉接
- refactor: cart foreach + callback !!!
- 記帳？store 隱藏並自行持有、只提供 getter、傳給 valuation 修改

## string

- fgets vs others
- str len/size/sizeof(char[])
- strchr vs strcspn
- strtok vs strtok_r、GNU_SOURCE (make file)
- strcpy/strncpy/strlcpy
- hashing: 演算法選擇、offset/prime 原理、性質需求

# general 實作

## header

- pragma once
- global.h / common.h
- header 引用關係 (怎麼拆分、要引用多少、循環引用(應該要是 DAG 才對))
- 何時該引用 header、何時僅前向宣告、前向宣告太多怎辦

## 雜

- 減少內部邏輯對自己 public API 的依賴，優先寫成 static function
- 常數: enum / const / macro
- inline 意義
- 何時要將一個邏輯寫成 function: >= 2 次引用就可以考慮
- PRIMoney: d vs %d
- struct = (struct) {.name = val} 沒提到的會怎樣
- 為何不要 typedef unname struct, 為何不要 typedef struct name {} name; -> 無法前向宣告 / namespace 污染
- commands_handler 一開始 cache 所有 store properties 好嗎
- macro: do {...} while (0) 為啥不 {...} 就好

# type
- typedef int Money ?
- size_t vs uint64_t
- char vs uint8_t

# git (?)

- commit msg (prefix 怎選)
- 分段 commit
- wip-sync (?)

#include <iostream>
#include <vector>
#include <list>
#include <algorithm>
#include <unordered_map>

using std::pair;
using std::make_pair;
using std::list;
/**
 * Get specified 4096 * n bytes from the memory.
 * @param n
 * @return the address of the block
 */
int* getNewBlock(int n);

/**
 * Free specified 4096 * n bytes from the memory.
 * @param block the pointer to the block
 * @param n
 */
void freeBlock(const int* block, int n);


class Allocator {  //int的分配

private:
    //内存块信息结构
    struct MemoryBlock {
        int* start;    //起始地址
        int block_size;    //大小（以4096字节为单位）
        int total_size_int;     //总int容量为(block_size * 1024)
        //（一个block有4096字节，一个int有4字节）
        list<pair<int, int>> free_list;  //空闲区间列表：（起始位置, 长度）
        
        //MemoryBlock的构造函数
        MemoryBlock(int* ptr, int size) : start(ptr), block_size(size), total_size_int(size * 1024) {
            // 初始时整个块都是空闲的
            free_list.push_back(make_pair(0, total_size_int));
        }
    };
    
    list<MemoryBlock> blocks; //所有内存块的列表
    std::unordered_map<int*, pair<MemoryBlock*, int>> alloc_map;
    //记录分配信息：指针 -> pair<块指针, 分配大小>

public:
    Allocator() {} //构造函数，开始时没有内存块，后面按需分配

    ~Allocator() { //析构函数，释放所有内存块（不管·有没有deallocate）
        for (auto& block : blocks) { 
            freeBlock(block.start, block.block_size);
        }
        blocks.clear();
        alloc_map.clear();
    }

    //分配大小为n的内存（n是int数）
    int* allocate(int n) {  
        //首先在当前块中找合适的空区间
        for (auto& block : blocks) {
            for (auto it = block.free_list.begin(); it != block.free_list.end(); it++) {
            //it：迭代器，list的遍历写法↑，其中begin()“指向”第一个元素，end()“指向”标示结束的地方（不在list中）

                if (it->second >= n) {  //右足够大的空区间
                    int* result = block.start + it->first;
                    alloc_map[result] = std::make_pair(&block, n);  //记录分配信息
                    
                    if (it->second == n) {  //正好用完
                        block.free_list.erase(it);
                    } else {  //标示长度为n区间已使用
                        it->first += n;
                        it->second -= n;
                    }
                    return result;
                }
            }
        }
        
        //现有块中无足够空间，申请新块
        //计算需要多少块（n是int数）
        int blocks_needed = (n + 1023) / 1024; //向上取整
        int* new_block_ptr = getNewBlock(blocks_needed);
        
        //创建新块
        MemoryBlock new_block(new_block_ptr, blocks_needed);
        blocks.push_back(new_block);
        MemoryBlock& added_block = blocks.back();  //新加入的block
        
        //从新块中分配内存
        auto& free_list = added_block.free_list;
        auto it = free_list.begin();
        
        if (it->second >= n) {
            int* result = added_block.start + it->first;
            //记录分配信息
            alloc_map[result] = make_pair(&added_block, n);
            
            if (it->second == n) 
                free_list.erase(it);
            else {
                it->first += n;
                it->second -= n;
            }
            return result;
        }
        //return nullptr;
    }

    void deallocate(int* pointer, int n) {
        auto it = alloc_map.find(pointer);
        MemoryBlock* block = it->second.first;
        int allocated_size = it->second.second;

        //从分配记录中移除
        alloc_map.erase(it);
        int offset = pointer - block->start;

        //释放空间加入空列表
        auto new_free = make_pair(offset, n);
        
        //找插入位置并合并相邻空区间
        auto free_it = block->free_list.begin();
        while (free_it != block->free_list.end()) {
            if (free_it->first > offset) {  //插入到当前位置之前
                block->free_list.insert(free_it, new_free);
                merge_free_intervals(block->free_list);  //合并空区间
                return;
            }
            free_it++;
        }
        
        //插入到列表末尾
        block->free_list.push_back(new_free);
        merge_free_intervals(block->free_list);
        
        //检查块是否完全空，如果是则释放
        if (block->free_list.size() == 1 && 
            block->free_list.front().first == 0 && 
            block->free_list.front().second == block->total_size_int) {
            //从blocks列表中移除并释放
            for (auto block_it = blocks.begin(); block_it != blocks.end(); block_it++) {
                if (&(*block_it) == block) {
                    freeBlock(block->start, block->block_size);
                    blocks.erase(block_it);
                    break;
                }
            }
        }
    }

private:
    //合并相邻的空区间以提高分配效率（因为不需要外部引用所以写在private里面）
    void merge_free_intervals(list<pair<int, int>>& free_list) {
        if (free_list.empty())
            return;
        
        //lambda表达式：按起始位置升序排序
        free_list.sort([](const auto& a, const auto& b) { 
            return a.first < b.first;
        });
        
        auto it = free_list.begin();  //开头的区间
        auto next = it;  //下一个区间
        next++;
        
        while (next != free_list.end()) {
            if (it->first + it->second == next->first) {  //若首尾相接，合并（不会有重叠部分）
                it->second += next->second;
                free_list.erase(next);
                next = it;
                next++;
            }
            else {
                it++;
                next++;
            }
        }
    }
};
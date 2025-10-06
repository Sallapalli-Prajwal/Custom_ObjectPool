#pragma once
#include <cstddef>
#include <new>
#include <type_traits>
#include <utility>
#include <memory>

namespace customObj::files {

template <typename ObjectT>
class ObjectPool final {
private:
    struct Node final {
        // Raw storage for ObjectT; no default construction happens here.
        alignas(ObjectT) unsigned char storage[sizeof(ObjectT)];
        Node* next = nullptr;
        bool  in_use = false;

        ObjectT* ptr() noexcept {
            // std::launder for safety with placement-new
            return std::launder(reinterpret_cast<ObjectT*>(storage));
        }
        const ObjectT* ptr() const noexcept {
            return std::launder(reinterpret_cast<const ObjectT*>(storage));
        }
    };

    struct Batch final {
        std::size_t size{};
        Node*       nodes{};
        Batch*      next{};
    };

    Batch*      batches_          = nullptr;  // list of all allocated batches
    Node*       unallocatedNodes_ = nullptr;  // free-list stack
    std::size_t capacity_         = 0;        // total nodes ever made available
    std::size_t allocated_        = 0;        // currently constructed objects

public:
    ObjectPool(const ObjectPool&)            = delete;
    ObjectPool& operator=(const ObjectPool&) = delete;

    ObjectPool() noexcept {
        initialize(*this, 1);
    }

    explicit ObjectPool(std::size_t preallocations) noexcept {
        initialize(*this, preallocations == 0 ? 1 : preallocations);
    }

    ObjectPool(ObjectPool&&) noexcept            = default;
    ObjectPool& operator=(ObjectPool&&) noexcept = default;

    ~ObjectPool() noexcept {
        // Best-effort: destroy any still-live objects, then free memory.
        for (Batch* b = batches_; b != nullptr; b = b->next) {
            for (std::size_t i = 0; i < b->size; ++i) {
                if (b->nodes[i].in_use) {
                    std::destroy_at(b->nodes[i].ptr());
                    b->nodes[i].in_use = false;
                }
            }
        }
        // Free batches
        Batch* cur = batches_;
        while (cur != nullptr) {
            Batch* nxt = cur->next;
            delete[] cur->nodes;
            delete   cur;
            cur = nxt;
        }
    }

    template <typename... ArgTs>
    ObjectT& alloc(ArgTs&&... args)
        noexcept(std::is_nothrow_constructible_v<ObjectT, ArgTs...>)
    {
        Node& node = getNode();
        ::new (static_cast<void*>(node.storage)) ObjectT(std::forward<ArgTs>(args)...);
        node.in_use = true;
        ++allocated_;
        return *node.ptr();
    }

    void free(ObjectT& object) noexcept(std::is_nothrow_destructible_v<ObjectT>) {
        // Object lives at offset 0 within Node, so ObjectT* and Node* share address.
        Node* node = reinterpret_cast<Node*>(std::addressof(object));
        std::destroy_at(node->ptr());
        node->in_use = false;
        node->next = unallocatedNodes_;
        unallocatedNodes_ = node;
        --allocated_;
    }

    std::size_t numAllocated() const noexcept { return allocated_; }
    std::size_t capacity()     const noexcept { return capacity_; }

private:
    static void initialize(ObjectPool& pool, std::size_t preallocations) noexcept {
        pool.pushBatch(preallocations);
    }

    Node& getNode() noexcept {
        if (unallocatedNodes_ == nullptr) {
            // Growth policy: allocate at least 1; typically double for amortized O(1).
            const std::size_t grow = capacity_ == 0 ? 1 : capacity_;
            pushBatch(grow);
        }
        Node* node = unallocatedNodes_;
        unallocatedNodes_ = unallocatedNodes_->next;
        return *node;
    }

    void pushBatch(std::size_t batchSize) noexcept {
        // Create a new batch and link it
        Batch* batch = new Batch;
        batch->size  = batchSize;
        batch->nodes = new Node[batchSize]; // OK: Node is trivially default-constructible
        batch->next  = batches_;
        batches_     = batch;

        // Push all nodes onto the free-list
        for (std::size_t i = 0; i < batchSize; ++i) {
            batch->nodes[i].in_use = false;
            batch->nodes[i].next   = unallocatedNodes_;
            unallocatedNodes_      = &batch->nodes[i];
        }

        capacity_ += batchSize;

        // Sanity: object storage must be at offset 0 so that &object == (Node*) this.
        static_assert(offsetof(Node, storage) == 0, "storage must be first member");
    }
};

} // namespace customObj::files

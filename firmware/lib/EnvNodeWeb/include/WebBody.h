// EnvNode: see repository LICENSE.
#pragma once
#include <Arduino.h>
#include <cstring>
#include <memory>
#include <new>
#include <utility>

namespace EnvNode {
// A normal page transfers its String unchanged. Large editors append into
// bounded blocks instead, and the sender releases each block after its last byte.
class WebBody {
public:
    static constexpr size_t BlockSize = 1024;
    static constexpr size_t MaxBytes = 65536;
    WebBody() = default;
    WebBody(String&& text) : text_(std::move(text)), remaining_(text_.length()) {}
    WebBody(const char* text) : WebBody(String(text)) {}
    WebBody(WebBody&& other) noexcept { *this = std::move(other); }
    WebBody& operator=(WebBody&& other) noexcept {
        if (this != &other) {
            clear();
            text_ = static_cast<const char*>(nullptr);
            text_ = std::move(other.text_);
            head_ = std::move(other.head_);
            tail_ = other.tail_;
            remaining_ = other.remaining_;
            other.tail_ = nullptr;
            other.remaining_ = 0;
        }
        return *this;
    }
    ~WebBody() { clear(); }
    size_t length() const { return remaining_; }
    const char* data() const { return head_ ? head_->bytes : text_.c_str(); }
    size_t frontSize() const { return head_ ? head_->used : text_.length(); }
    void pop() {
        remaining_ -= frontSize();
        if (head_) {
            auto next = std::move(head_->next);
            head_ = std::move(next);
            if (!head_) tail_ = nullptr;
        } else {
            // Arduino String assignment from "" can retain the old allocation.
            text_ = static_cast<const char*>(nullptr);
        }
    }
    bool append(const char* data, size_t count) {
        if (!text_.isEmpty() || count > MaxBytes - remaining_) return false;
        while (count) {
            if (!tail_ || tail_->used == BlockSize) {
                auto& slot = tail_ ? tail_->next : head_;
                slot.reset(new (std::nothrow) Block);
                if (!slot) return false;
                tail_ = slot.get();
            }
            const size_t room = BlockSize - tail_->used;
            const size_t n = count < room ? count : room;
            memcpy(tail_->bytes + tail_->used, data, n);
            tail_->used += n;
            remaining_ += n;
            data += n;
            count -= n;
        }
        return true;
    }
    bool splice(WebBody&& blocks) {
        if (this == &blocks || !text_.isEmpty() || !blocks.text_.isEmpty()
            || blocks.length() > MaxBytes - remaining_) return false;
        if (!blocks.head_) return true;
        (tail_ ? tail_->next : head_) = std::move(blocks.head_);
        tail_ = blocks.tail_;
        remaining_ += blocks.remaining_;
        blocks.tail_ = nullptr;
        blocks.remaining_ = 0;
        return true;
    }
private:
    struct Block {
        std::unique_ptr<Block> next;
        size_t used = 0;
        char bytes[BlockSize];
    };
    void clear() { while (head_) pop(); }
    String text_;
    std::unique_ptr<Block> head_;
    Block* tail_ = nullptr;
    size_t remaining_ = 0;
};
}

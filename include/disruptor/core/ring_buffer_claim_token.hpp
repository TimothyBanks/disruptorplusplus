#pragma once

#include <utility>

namespace disruptor::core {

template <typename RingBuffer>
class ring_buffer_claim_token
{
public:
    using ring_buffer_type = RingBuffer;
    using event_type = typename ring_buffer_type::event_type;
    using sequence_value_type = typename ring_buffer_type::sequence_value_type;

    /// Creates a token that owns publication rights for a claimed slot.
    ring_buffer_claim_token(ring_buffer_type& owner, sequence_value_type sequence) noexcept
        : owner_(&owner),
          sequence_(sequence)
    {
    }

    ring_buffer_claim_token(const ring_buffer_claim_token&) = delete;
    auto operator=(const ring_buffer_claim_token&) -> ring_buffer_claim_token& = delete;

    /// Transfers ownership of the claim token to a new object.
    ring_buffer_claim_token(ring_buffer_claim_token&& other) noexcept
        : owner_(std::exchange(other.owner_, nullptr)),
          sequence_(other.sequence_),
          published_(other.published_)
    {
        other.published_ = true;
    }

    /// Transfers publication responsibility from another claim token.
    auto operator=(ring_buffer_claim_token&& other) noexcept -> ring_buffer_claim_token&
    {
        if (this != &other) {
            owner_ = std::exchange(other.owner_, nullptr);
            sequence_ = other.sequence_;
            published_ = other.published_;
            other.published_ = true;
        }
        return *this;
    }

    /// Returns a mutable reference to the preallocated event for the claimed slot.
    [[nodiscard]] auto get() noexcept -> event_type&
    {
        return owner_->get(sequence_);
    }

    /// Returns the claimed sequence number associated with this token.
    [[nodiscard]] auto sequence() const noexcept -> sequence_value_type
    {
        return sequence_;
    }

    /// Publishes the claimed sequence if it has not already been published.
    void publish() noexcept
    {
        if (owner_ != nullptr && !published_) {
            owner_->publish(sequence_);
            published_ = true;
        }
    }

    /// Reports whether this token has already completed publication.
    [[nodiscard]] auto published() const noexcept -> bool
    {
        return published_;
    }

private:
    ring_buffer_type* owner_ = nullptr;
    sequence_value_type sequence_ {};
    bool published_ = false;
};

} // namespace disruptor::core

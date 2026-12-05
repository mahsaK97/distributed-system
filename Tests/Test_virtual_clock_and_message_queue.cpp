#include <gtest/gtest.h>
#include "../../include/Node/VirtualClock.h"
#include "../../include/Protocol/MessageQueue.h"

TEST(VirtualClockTest, StartsAtZeroAndTicks)
{
    VirtualClock clock;
    EXPECT_EQ(clock.now(), 0);
    clock.tick();
    clock.tick();
    clock.tick();
    EXPECT_EQ(clock.now(), 3);

    clock.reset();
    EXPECT_EQ(clock.now(), 0);

}
TEST(MessageQueueTest, DeliversInFifoOrder)
{
    MessageQueue q;
    EXPECT_TRUE(q.IsEmpty());
    Message first{};
    first.Header.message_id =1;
    Message second{};
    second.Header.message_id =2;


    q.push(first);
    q.push(second);


    Message out{};
    ASSERT_TRUE(q.pop(out));
    EXPECT_EQ(out.Header.message_id, 1);
    ASSERT_TRUE(q.pop(out));
    EXPECT_EQ(out.Header.message_id, 2);

    EXPECT_FALSE(q.pop(out));
    EXPECT_TRUE(q.IsEmpty());

}

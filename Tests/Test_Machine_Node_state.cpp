#include <gtest/gtest.h>
#include "Node/Node.h"
#include "Raft/RaftNode.h"


TEST(NodeTest, StartAsFollowerInTermZero)
{
    Node node(1,"192.168.10.1", 9001);
    EXPECT_EQ(node.getState(), NodeState::Follower);
    EXPECT_EQ(node.getTerm(), 0);
}

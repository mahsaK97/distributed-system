#include <gtest/gtest.h>
#include "Node/Node.h"
#include "Raft/RaftNode.h"


TEST(NodeTest, StartAsFollowerInTermZero)
{
    Node node(1,"192.168.10.1", 9001);
    EXPECT_EQ(node.getState(), NodeState::Follower);
    EXPECT_EQ(node.getTerm(), 0);
}

TEST(RaftNodeTest, GrantsVoteOnlyOncePerTerm)
{
    Node node(1, "192.168.10.2", 9001);
    RaftNode raft(node, {});

    RequestVote a{}; a.term=1; a.CandidateId =2;
    RequestVote b{}; b.term =1; b.CandidateId =3;


    EXPECT_TRUE(raft.handleRequestVote(a,0).VoteGranted);
    EXPECT_FALSE(raft.handleRequestVote(b,0).VoteGranted);
}

TEST(ElectionTimeoutTest, ElectionTimeoutIsInRange)
{
    Node node(2, "192.168.20.3", 9002);

    EXPECT_GE(node.getElectionTimeout(), 5);
    EXPECT_LE(node.getElectionTimeout(),10);

}

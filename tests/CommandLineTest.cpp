#include "stdafx.h"
#include "TestApp.h"

#include <SynesthesiaFramework/app/CommandLine.h>
using namespace SynesthesiaFramework;

TEST(CommandLineTest, FindsOptions)
{
    SetCommandLine({ "-unattended", "-api", "d3d11" });
    EXPECT_TRUE(CommandLine::Has("-unattended"));
    EXPECT_TRUE(CommandLine::IsUnattended());
    EXPECT_FALSE(CommandLine::Has("-deterministic"));
    EXPECT_FALSE(CommandLine::IsDeterministic());
    EXPECT_FALSE(CommandLine::Has("-un"));
    EXPECT_FALSE(CommandLine::Has("program.exe"));
}

TEST(CommandLineTest, ReturnsValues)
{
    SetCommandLine({ "-screenshot", "folder with spaces/image.png", "30", "-api", "d3d11" });
    EXPECT_EQ("folder with spaces/image.png", CommandLine::GetValue("-screenshot"));
    EXPECT_EQ("30", CommandLine::GetValue("-screenshot", 1));
    EXPECT_EQ("d3d11", CommandLine::GetValue("-api"));
}

TEST(CommandLineTest, ReturnsNothingForMissingValues)
{
    SetCommandLine({ "-screenshot", "image.png" });
    EXPECT_EQ("", CommandLine::GetValue("-screenshot", 1));
    EXPECT_EQ("", CommandLine::GetValue("-screenshot", 100));
    EXPECT_EQ("", CommandLine::GetValue("-api"));
    EXPECT_EQ(0.f, CommandLine::GetFloat("-screenshot", 1));

    SetCommandLine({});
    EXPECT_EQ("", CommandLine::GetValue("-screenshot"));
}

TEST(CommandLineTest, ReturnsNumbers)
{
    SetCommandLine({ "-camera-position", "-740", "0.5", "1e2" });
    EXPECT_EQ(-740.f, CommandLine::GetFloat("-camera-position"));
    EXPECT_EQ(0.5f, CommandLine::GetFloat("-camera-position", 1));
    EXPECT_EQ(100.f, CommandLine::GetFloat("-camera-position", 2));
}

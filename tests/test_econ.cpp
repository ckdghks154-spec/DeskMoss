// test_econ.cpp
#include <doctest/doctest.h>
#include "../src/econ.h"

TEST_CASE("Price formula garden expansion") {
    using namespace DeskMoss;
    
    // n=0: floor(25 * 1.35^0) = floor(25) = 25
    REQUIRE(GetGardenExpansionPrice(0) == 25);
    
    // n=1: floor(25 * 1.35^1) = floor(33.75) = 33
    REQUIRE(GetGardenExpansionPrice(1) == 33);
    
    // n=15: floor(25 * 1.35^15) 
    // 1.35^15 ≈ 81.37, 25 * 81.37 ≈ 2034.25, floor = 2034
    REQUIRE(GetGardenExpansionPrice(15) == 2034);
}

TEST_CASE("Price formula mossling adoption") {
    using namespace DeskMoss;
    
    // n=0: floor(60 * 1.55^0) = floor(60) = 60
    REQUIRE(GetMosslingAdoptPrice(0) == 60);
    
    // n=1: floor(60 * 1.55^1) = floor(93) = 93
    REQUIRE(GetMosslingAdoptPrice(1) == 93);
    
    // n=11 (to hit max of 12): should give high price
    REQUIRE(GetMosslingAdoptPrice(11) > 1000);
}

TEST_CASE("Dew multiplier mossling bonus") {
    using namespace DeskMoss;
    
    // 0 mosslings: 1.0x
    REQUIRE(GetDewMultiplier(0) == 1.0);
    
    // 1 mossling: 1.08x
    REQUIRE(GetDewMultiplier(1) == 1.08);
    
    // 12 mosslings: 1.0 + 12*0.08 = 1.96x
    REQUIRE(GetDewMultiplier(12) == 1.96);
}
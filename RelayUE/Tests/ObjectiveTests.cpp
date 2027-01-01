#include "../Source/RelayUE/RelayObjective.h"
#include <cassert>
#include <initializer_list>
#include <cmath>
#include <cstdio>

int main()
{
    FRelayObjective Round;
    Round.Advance(1,false,false);
    assert(Round.Capture==0 && Round.Seconds==179);
    Round.Advance(2,true,true);
    assert(Round.bContested && Round.Capture==0);
    Round.Advance(4,true,false);
    assert(!Round.bContested && Round.Capture==80 && Round.Distance==0);
    Round.Advance(2,true,false);
    assert(Round.Capture==100 && Round.Distance==220);
    Round.Advance(1,true,true);
    Round.Advance(2,false,false);
    assert(Round.Distance==220);
    Round.Advance(14,true,false);
    assert(Round.Won() && Round.Distance==2400);
    float EndTime=Round.Seconds;
    Round.Advance(1,true,false);
    assert(Round.Seconds==EndTime);
    Round={};
    Round.Advance(179,false,false);
    Round.Advance(20,true,false);
    assert(Round.Finished() && !Round.Won() && Round.Capture==20);
    for(int FPS : {30,60,144,240})
    {
        Round={};
        for(int I=0;I<10*FPS;++I) Round.Advance(1.f/FPS,true,false);
        assert(std::abs(Round.Distance-1100.f)<.25f);
    }
    puts("PASS - capture, contest, escort, time limit, win, reset and frame-rate independence");
}

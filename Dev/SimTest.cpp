#include "FoldRun.h"
#include <cstdio>
#include <cstdlib>
#include <cassert>
using namespace FoldSim;
int main(int argc,char**argv)
{
    int Cases=argc>1?std::atoi(argv[1]):20;
    int Trips=0,Fault=0,Lost=0;
    double Km=0;
    for(int G=0;G<6;++G)
    {
        for(int P=0;P<4;++P)
        for(int I=0;I<(G==2 || G==3?Cases:1);++I)
        {
            unsigned Key=451931u+I*23339u;
            Run S;
            S.Start(Mode(G),Key);
            auto& R=S.R;
            for(int T=0;T<42000 && !R.Done && (G!=2 || R.X<600000.f);++T)
            {
                Controls Q=S.Pilot(P&1, P&2);
                S.Tick(Q);
                assert(std::isfinite(R.X) && std::isfinite(R.Z) && std::abs(R.Y)<600.f && R.X>=0);
                assert(R.Side>=0 && R.Side<4 && R.Lane>=-1 && R.Lane<=1);
                for(auto E:S.Events) if(E.What==Event::Hit && Fault<25)
                    std::printf("  fault mode=%d pilot=%d seed=%u cause=%d x=%.2f y=%.2f z=%.2f side=%d at %.2fs\n",G,P,Key,int(E.Why),E.X,E.Y,E.Z,E.Side,R.Clock);
            }
            Fault+=R.Hits;
            bool pass=R.Won || (G==2 && R.X>=600000.f);
            if(!pass) ++Lost;
            ++Trips; Km+=R.X/100000.;
            if(!I) std::printf("mode=%d pilot=%d  %s  %.0fm  %.2fs  %d folds, %d hits, %d perfect, %d birds, %d rings, %d rides, %d pts\n",
             G,P,pass?"OK":"X",R.X/100,R.Clock,R.Folds,R.Hits,R.Perfects,R.Birds,R.Halos,R.Flights,R.Total());
        }
    }
    Run S;S.Start(Mode::Voyage,2);
    for(int I=0;I<4500;++I) S.Tick({});
    std::printf("recovery test after 37.5s   %.0fm, %d rewind(s)\n",S.R.X/100,S.R.Hits);
    assert(S.R.X>25500.f && S.R.Hits>=2);
    std::printf("%d trials, %.2f km, %d contacts, %d failures\n",Trips,Km,Fault,Lost);
    return (Lost || Fault)?1:0;
}
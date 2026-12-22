#pragma once
// A small handwritten greeting on a 448 x 228 canvas. The same pen path
// goes through the correspondence tool as a drawing made with the mouse.
inline void homecoming(mail::Draft& pad){
    pad.clear();
    float ox=0,oy=0,zoom=1;
    auto at=[&](int v){
        float x=float(v/1000),y=float(v%1000);
        float u=ox+x*zoom,v0=oy+y*zoom;
        return V{(u-224)/231.f,(113-v0+.018f*(u-224))/231.f,0};
    };
    // x * 1000 + y
    auto touch=[&](std::initializer_list<int> list){
       vector<V> a;for(int v:list)a.push_back(at(v));
       pad.add(a[0],true);
       for(int i=0;i+1<(int)a.size();i++){
          auto p=a[max(0,i-1)],q=a[i],r=a[i+1],s=a[min(int(a.size())-1,i+2)];
          int n=clamp(int(len(q-r)*132),3,80);
          for(int k=1;k<=n;k++)pad.add(cat(p,q,r,s,k/float(n)),false);
       }
    };
    ox=9;oy=52;zoom=.98f;
    // 欢
    touch({8031,15031,42024,43028,32052,20071,6079});
    touch({11040,25050,39065,41070});
    touch({65006,59022,50039,45044});
    touch({57027,71024,94020,93024,82039});
    touch({70033,65053,55072,42084,30090});
    touch({65052,77067,90079,100081});
    ox=116;oy=47;
    // 迎
    touch({10013,17015,24023});
    touch({6046,24040,25047,19058,21061,25065,17075});
    touch({55008,46016,37020});
    touch({35019,36025,35060,37061,49051});
    touch({59017,59044,58073});
    touch({59017,80013,87013,86033,83053,79057,70051});
    touch({2082,14075,24073,41078,66085,86086,97083});
    ox=228;oy=53;
    // 回
    touch({13014,15020,16047,17083,16087});
    touch({16017,46014,83011,87015,84047,82078,80086});
    touch({33033,36038,37063});
    touch({36037,62032,65035,59058});
    touch({37061,52058,63058});
    touch({17082,44079,80078});
    ox=333;oy=45;
    // 家
    touch({42003,50009,53015});
    touch({14020,13028,7037});
    touch({14024,47021,88016,89019,78030});
    touch({24038,45035,72031});
    touch({50035,39044,27050,10054});
    touch({38046,49053,55066,54084,47093,35087});
    touch({47052,32064,12071});
    touch({53063,35077,11086});
    touch({82042,70052,58057});
    touch({58056,71066,87076,99078});
    // A very small boat following the light across the bay.
    ox=0;oy=14;zoom=1;
    touch({26175,69167,116169,153178,197181,239175,275168,310166,355172,393173,422168});
    touch({121185,155191,191193,219191});
    touch({268181,291178,317178,348184,376185});
    oy=0;
    // Two gulls.
    touch({118031,129030,137036,144027,154023});
    touch({165020,171019,177023,182016,189015});
    oy=14;ox=-12;
    touch({347163,355162,373160,399155,390167,359168,347163});
    touch({359156,373134,378154,359156});
    touch({378134,391149,382151,378134});
}
inline film::Phrase welcomePhrase(){
    film::Phrase p;p.note={0,3,4};p.offset={0,.786f,2.173f};p.last=5;p.confirm=1;return p;
}

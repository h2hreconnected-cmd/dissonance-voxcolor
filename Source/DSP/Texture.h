#pragma once
// Included inside vox after edge(). Work only on the selected source range.
inline void texture(Buffer& out,const Paint& r,int rate,int lead){
    const int n=r.b-r.a,start=lead+r.a;
    const auto& v=r.v;
    Buffer src(2,n);
    for(int c=0;c<2;c++)src.copyFrom(c,0,out,c,start,n);
    for(int c=0;c<2;c++){
        auto* data=src.getReadPointer(c);
        auto sample=[&](double t){
            if(t<0||t>=n)return 0.f;
            int k=int(t);
            return data[k]+float(t-k)*(data[jmin(k+1,n-1)]-data[k]);
        };
        auto low=[rate](float hz){return 1.f-std::exp(-6.2831853f*hz/rate);};
        float lp=0,hp=0,hp2=0,hp3=0,lp2=0,lp3=0;
        const float highPass=low(v[1]),lowPass=low(v[2]);
        double phase=0;
        const float side=c?1.f:-1.f;
        for(int i=0;i<n;i++){
            float x=data[i],y=x,t=float(i)/jmax(1,n-1);
            double sec=double(i)/rate;
            switch(r.fx){
                case 5:{
                    double delay=rate*(.00004*v[2]*(1+std::sin(4.4*sec))+.000004*v[3]*(1+std::sin(54*sec)));
                    float drive=1+v[1]*.07f;
                    y=std::tanh(sample(i-delay)*drive)/std::tanh(drive);
                    lp+=low(400+v[4]*180)*(y-lp);y=lp;break;
                }
                case 6:{
                    double d=rate*.001*(v[1]+side*v[3]*.04+v[2]*.08*std::sin(sec*3+side));
                    // Keep the lead vocal while the delayed voice builds up.
                    double maxDelay=rate*.001*(v[1]+v[3]*.04+v[2]*.08);
                    d=jmax(0.,d)*jmin(1.,.4*n/maxDelay);
                    float onset=jlimit(0.f,1.f,float(i-d)/jmax(1,jmin(n/10,rate/500)));
                    y=x+.75f*onset*sample(i-d)*std::sqrt(1+side*v[4]*.01f)*Decibels::decibelsToGain(v[5]);break;
                }
                case 7:{
                    // Band-limit the saturated voice before reducing bit depth.
                    float phone=std::tanh(x*(1+.1f*v[4]));
                    for(float* state:{&hp,&hp2,&hp3}){
                        *state+=highPass*(phone-*state);
                        phone-=*state;
                    }
                    for(float* state:{&lp,&lp2,&lp3}){
                        *state+=lowPass*(phone-*state);
                        phone=*state;
                    }
                    float steps=std::exp2(v[3]-1);
                    y=std::round(phone*steps)/steps;break;
                }
                case 8:{
                    float rise=std::pow(jmin(1.f,t*v[3]),v[2]);
                    int grain=jmax(8,rate/22);
                    auto voice=[&](double offset){
                        double pos=std::fmod(phase+offset,grain);
                        return sample(i+pos-grain*.5)*float(.5-.5*std::cos(6.2831853*pos/grain));
                    };
                    y=voice(0)+voice(grain*.5);
                    phase+=std::exp2(v[1]*rise/12.)-1;
                    lp+=low(250+rise*v[4])*(y-lp);y=lp;break;
                }
                case 9: case 10:{
                    int hop=jmax(2,roundToInt(rate*v[1]*.0005f));
                    auto grain=[&](int k){
                        unsigned hash=unsigned(k)*2654435761u;
                        float jitter=(float(hash>>16)/32768.f-1)*hop*v[3]*.01f;
                        double center=r.fx==9?v[2]*.01*(n-1):double(k)*hop/v[2];
                        int local=i-k*hop;
                        return sample(jlimit(0.,double(n-1),center+jitter+local*std::exp2(v[4]/12.)))*
                            float(.5+.5*std::cos(3.14159265*local/hop));
                    };
                    y=grain(i/hop)+grain(i/hop+1);break;
                }
                case 11:{
                    double speed=v[1]*std::exp2(v[2]/12.);
                    y=sample(n-1-std::fmod(i*speed,n))*edge(i,n,rate,v[3]);
                    lp+=low(v[4])*(y-lp);y=lp;break;
                }
            }
            if(r.fx!=6)y*=Decibels::decibelsToGain(v[5]);
            out.setSample(c,start+i,x+(y-x)*v[0]*.01f*edge(i,n,rate,r.fadeMs));
        }
    }
}

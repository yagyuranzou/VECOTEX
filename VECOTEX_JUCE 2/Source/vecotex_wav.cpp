#include "vecotex_dsp.hpp"
#include <cstdint>
#include <cstring>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

static std::uint16_t u16(const unsigned char* p) { return std::uint16_t(p[0] | (p[1] << 8)); }
static std::uint32_t u32(const unsigned char* p) { return std::uint32_t(p[0] | (p[1] << 8) | (p[2] << 16) | (p[3] << 24)); }
static void put16(std::ofstream& f, std::uint16_t v) { char b[2] = {char(v), char(v >> 8)}; f.write(b, 2); }
static void put32(std::ofstream& f, std::uint32_t v) { char b[4] = {char(v), char(v >> 8), char(v >> 16), char(v >> 24)}; f.write(b, 4); }

int main(int argc, char** argv) {
    if (argc < 3) {
        std::cerr << "Usage: vecotex_wav input.wav output.wav [form mutation density movement coupling feedback chaos mix output]\n";
        return 2;
    }
    std::ifstream in(argv[1], std::ios::binary);
    if (!in) { std::cerr << "Cannot open input file.\n"; return 1; }
    std::vector<unsigned char> bytes((std::istreambuf_iterator<char>(in)), {});
    if (bytes.size() < 44 || std::memcmp(bytes.data(), "RIFF", 4) || std::memcmp(bytes.data()+8, "WAVE", 4)) {
        std::cerr << "Input must be a RIFF/WAVE file.\n"; return 1;
    }
    std::uint16_t format=0, channels=0, bits=0; std::uint32_t rate=0; std::size_t dataPos=0, dataSize=0;
    for (std::size_t p=12; p+8<=bytes.size();) {
        const auto size=u32(bytes.data()+p+4);
        if (p+8+size>bytes.size()) break;
        if (!std::memcmp(bytes.data()+p,"fmt ",4) && size>=16) { format=u16(bytes.data()+p+8); channels=u16(bytes.data()+p+10); rate=u32(bytes.data()+p+12); bits=u16(bytes.data()+p+22); }
        if (!std::memcmp(bytes.data()+p,"data",4)) { dataPos=p+8; dataSize=size; break; }
        p += 8 + size + (size & 1u);
    }
    if (channels<1 || channels>2 || !rate || !dataSize || (format!=1 && format!=3) || (bits!=16 && bits!=24 && bits!=32)) {
        std::cerr << "Supported input: mono/stereo PCM 16/24/32-bit or IEEE float32 WAV.\n"; return 1;
    }
    if (format==3 && bits!=32) { std::cerr << "IEEE float WAV must be 32-bit.\n"; return 1; }
    const std::size_t bytesPerSample=bits/8, frameBytes=bytesPerSample*channels;
    const std::size_t frames=dataSize/frameBytes;
    std::vector<float> left(frames), right(frames);
    auto decode=[&](const unsigned char* p)->float {
        if (format==3) { float v; std::memcpy(&v,p,4); return v; }
        if (bits==16) return static_cast<std::int16_t>(u16(p))/32768.0f;
        if (bits==24) { std::int32_t v=(std::int32_t(p[0])|(std::int32_t(p[1])<<8)|(std::int32_t(p[2])<<16)); if(v&0x800000)v|=~0xffffff; return v/8388608.0f; }
        return static_cast<std::int32_t>(u32(p))/2147483648.0f;
    };
    for(std::size_t i=0;i<frames;++i) { left[i]=decode(bytes.data()+dataPos+i*frameBytes); right[i]=channels>1?decode(bytes.data()+dataPos+i*frameBytes+bytesPerSample):left[i]; }
    vecotex::Parameters p;
    float* fields[]={&p.form,&p.mutation,&p.density,&p.movement,&p.coupling,&p.feedback,&p.chaos,&p.mix,&p.output};
    for(int i=3;i<argc && i<12;++i) *fields[i-3]=std::stof(argv[i]);
    vecotex::Processor processor; processor.prepare(rate,channels,512); processor.setParameters(p);
    float* ptrs[]={left.data(),right.data()}; processor.process(ptrs,channels,static_cast<int>(frames));
    std::ofstream out(argv[2],std::ios::binary); if(!out){std::cerr<<"Cannot open output file.\n";return 1;}
    const std::uint32_t outBytes=static_cast<std::uint32_t>(frames*frameBytes);
    out.write("RIFF",4); put32(out,36+outBytes); out.write("WAVEfmt ",8); put32(out,16); put16(out,1); put16(out,channels); put32(out,rate); put32(out,rate*frameBytes); put16(out,static_cast<std::uint16_t>(frameBytes)); put16(out,bits); out.write("data",4); put32(out,outBytes);
    out.close();
    // Output is normalized to PCM16 for a portable first prototype.
    std::ofstream finalOut(argv[2],std::ios::binary|std::ios::trunc);
    auto encode=[&](float x) { x=std::max(-1.0f,std::min(0.999969f,x)); const auto v=static_cast<std::int16_t>(x*32767.0f); put16(finalOut,static_cast<std::uint16_t>(v)); };
    const std::uint32_t pcmBytes=static_cast<std::uint32_t>(frames*channels*2);
    finalOut.write("RIFF",4); put32(finalOut,36+pcmBytes); finalOut.write("WAVEfmt ",8); put32(finalOut,16); put16(finalOut,1); put16(finalOut,channels); put32(finalOut,rate); put32(finalOut,rate*channels*2); put16(finalOut,channels*2); put16(finalOut,16); finalOut.write("data",4); put32(finalOut,pcmBytes);
    for(std::size_t i=0;i<frames;++i){encode(left[i]);if(channels>1)encode(right[i]);}
    std::cout << "VECOTƎX VT-001 processed " << frames << " frames at " << rate << " Hz.\n";
    return 0;
}

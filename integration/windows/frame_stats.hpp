#pragma once
#include <array>
#include <algorithm>
#include <filesystem>
#include <fstream>
class FrameStats {
 std::array<double,300> work{},audio{},interval{},input{};unsigned cursor=0,count=0;
 static double mean(const std::array<double,300>& data,unsigned n){double sum=0;for(unsigned i=0;i<n;i++)sum+=data[i];return n?sum/n:0;}
 static double p95(std::array<double,300> data,unsigned n){if(!n)return 0;std::sort(data.begin(),data.begin()+n);return data[std::min(n-1,unsigned(n*0.95))];}
public:
 void add_input(double value){input[(cursor+299)%300]=value;}
 void add(double compute_ms,double audio_ms,double submit_interval_ms){work[cursor]=compute_ms;audio[cursor]=audio_ms;interval[cursor]=submit_interval_ms;cursor=(cursor+1)%300;count=std::min(count+1,300u);}
 void write(const std::filesystem::path& path)const{std::ofstream f(path);f<<"{\"fields_sampled\":"<<count<<",\"target_field_ms\":20,\"compute_mean_ms\":"<<mean(work,count)<<",\"compute_p95_ms\":"<<p95(work,count)<<",\"audio_submit_mean_ms\":"<<mean(audio,count)<<",\"audio_submit_p95_ms\":"<<p95(audio,count)<<",\"presentation_interval_mean_ms\":"<<mean(interval,count)<<",\"presentation_interval_p95_ms\":"<<p95(interval,count)<<",\"input_mean_ms\":"<<mean(input,count)<<",\"input_p95_ms\":"<<p95(input,count)<<",\"input_max_ms\":"<<*std::max_element(input.begin(),input.end())<<",\"presentation_interval_max_ms\":"<<*std::max_element(interval.begin(),interval.end())<<",\"scope\":\"Recent host timings; presentation submission is not physical display refresh\"}";}
};

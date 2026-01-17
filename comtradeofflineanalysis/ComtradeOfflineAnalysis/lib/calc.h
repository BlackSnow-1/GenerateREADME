/*
* Copyright (c) 2000-2022 Coslight electric and automation Co.LTD
  FileName:		calc.hpp
  Author:		李海波
  Version:		1.0
  Date:			2022-07-07
  Description:	周期信号计算相关函数头文件
  others:
  Function List:
                1.calc_seq
                2.get_complex_amp_ang
                3.calc_fft
                4.calc_wave_value
                5.get_wave_base_value
                6.calc_seq_with_complex
  History:
    2022-07-14：
        1.修订算法，增加get_wave_base_value直接获取复数，便于计算
        2.修订，完善cos、sin两种获取数据方式
        3.增加一个get_complex_amp_ang 接口，输入参数不同
        4.修订calc_wave_value，增加cos、sin的选项
        5.增加calc_seq_with_complex函数
        6.采用std:atan2 计算给出实部虚部的复数相位
*/
#ifndef COSLIGHT_CALC_H
#define COSLIGHT_CALC_H

#include <complex>
#include <cmath>
#include "lib/fftw3.h"

#define PI       3.14159265358979323846   // pi

/*
函数名：		calc_seq_with_complex
日期：		2022-07-08
功能：		使用3相复数计算正序、负序、零序的复数
输入参数：
            a_xr A相实部 a_xi A相虚部
            b_xr B相实部 b_xi B相虚部
            c_xr C相实部 c_xi C相虚部
输出参数：
            L1 正序的复数
            L2 负序的复数
            L3 零序的复数
返回值：
修改记录：
*/
void calc_seq_with_complex(double a_xr, double a_xi, double b_xr, double b_xi, double c_xr, double c_xi
    , std::complex<double> & L1, std::complex<double> &L2, std::complex<double> &L0);
/*
函数名：		calc_seq_with_complex
日期：		2022-07-08
功能：		使用3相复数计算正序、负序、零序的复数
输入参数：
            *pL 3项的复数值指针
输出参数：
            L1 正序的复数
            L2 负序的复数
            L3 零序的复数
返回值：
修改记录：
*/
void calc_seq_with_complex(std::complex<double> *pL,std::complex<double> & L1, std::complex<double> &L2, std::complex<double> &L0);
/*
函数名：		calc_seq
日期：		2022-07-08
功能：		计算正序、负序、零序的复数
输入参数：
            a_amp A相有效值 a_ang A相相角
            b_amp B相有效值 b_ang B相相角
            c_amp C相有效值 c_ang C相相角
输出参数：
            L1 正序的复数
            L2 负序的复数
            L3 零序的复数
返回值：
修改记录：
*/
void calc_seq(double a_amp, double a_ang, double b_amp, double b_ang, double c_amp, double c_ang
    , std::complex<double> & L1, std::complex<double> &L2, std::complex<double> &L0);
/*
函数名：		get_complex_amp_ang
日期：		2022-07-08
功能：		计算复数的幅值（有效值）、相位
输入参数：
            L 复数值
输出参数：
            amp 有效值
            ang 相位
返回值：
修改记录：
*/
void get_complex_amp_ang(std::complex<double> L, double & amp, double & ang);//有效值
void get_complex_amp_ang_1(std::complex<double> L, double & amp, double & ang);//幅值
/*
函数名：		get_complex_amp_ang
日期：		2022-07-08
功能：		计算复数的幅值（有效值）、相位
输入参数：
            xr  实部
            xi  虚部
输出参数：
            amp 有效值
            ang 相位
返回值：
修改记录：
*/
void get_complex_amp_ang(double xr,double xi, double & amp, double & ang);
/*
函数名：		calc_fft
日期：		2022-07-08
功能：		使用FFT算法计算1周波数据的频谱（复数值）
输入参数：
            N      周波采样点数量 (1周波数据点数 = 20 / 1000/采样频率)
            pVar   瞬时值数据点，应满足N个数
输出参数：
            complex 计算得到的频谱数据 (复数，使用double[2]表示，下标0表示实部、下标1表示虚部)
返回值：
注意事项：
            1.complex指针指向的内存需要使用FFTW的专用函数申请和释放，内存的申请和释放由调用者负责
            2.可调用calc_wav_value函数直接获取幅值相位，如需要使用波形的频谱复数值则可调用此函数
修改记录：
*/
void calc_fft(int N, double * pVar, fftw_complex* complex);
/*
函数名：		get_wave_base_value
日期：		2022-07-14
功能：		使用FFT算法计算波形相关数据获取基波数据复数值
输入参数：
            N	   周波采样点数量 (1周波数据点数 = 20 / 1000/采样频率)
            pVar   瞬时值数据点，应满足N个数
            type   数值算法 0-正弦 1-余弦
输出参数：
            xr	   基波实部
            xi	   基波虚部
返回值：
注意事项：
修改记录：
*/
void get_wave_base_value(int N, double *pVar, double &xr, double &xi,int type=0);
/*
函数名：		calc_wave_value
日期：		2022-07-08
功能：		使用FFT算法计算波形相关数据（直流分量、基波有效值、各次谐波值，基波相位）
输入参数：
            N	   周波采样点数量 (1周波数据点数 = 20 / 1000/采样频率)
            pVar   瞬时值数据点，应满足N个数
            type   数值算法 0-正弦 1-余弦
输出参数：
            p_amp 计算得到的有效值 (下标0表示直流分量、下标1表示基波有效值、下标2表示二次谐波、依次类推)
            p_amp的数据区长度不小于（number/2+1）
            ang	  计算得到的基波相位 (-pi 到 +pi)
返回值：
注意事项：
修改记录：
*/
void calc_wave_value(int N, double *pVar, double *p_amp, double &ang, int type = 0);
/*
函数名：		calc_rms_value
日期：		2022-07-13
功能：		计算真有效值
输入参数：
            n	   周波采样点数量 (1周波数据点数 = 20 / 1000/采样频率)
            in	   瞬时值数据点，应满足n个数
输出参数：

返回值：		真有效值
注意事项：
修改记录：
*/
double calc_rms_value(int n, double *in);
/*
函数名：		calc_phase_impedance
日期：		2022-07-15
功能：		计算单相阻抗
输入参数：
            pV	   电压的复数值 依次为a、b、c三项
            pI	   电流的复数值 依次为a1、b1、c1、a2、b2、c2、a3、b3、c3
            num_I  电流的分支数 1<=num_I<=3
输出参数：
            pZ     单相阻抗的复数值
返回值：
注意事项：	最多支持电流分支数：3.
            注意电流参数传入的结构
修改记录：
*/
void calc_phase_impedance(std::complex<double> * pV,std::complex<double> *pI,int num_I,std::complex<double> *pZ);
/*
函数名：		calc_earth_impedance
日期：		2022-07-15
功能：		计算单相接地阻抗
输入参数：
            pV	   电压的复数值 依次为a、b、c三项
            pI	   电流的复数值 依次为a1、b1、c1、a2、b2、c2、a3、b3、c3
            num_I  电流的分支数 1<=num_I<=3
            dir_I  电流方向 0:正向；1：反向
            z1     线路正序阻抗
            z0     线路零序阻抗
输出参数：
            pZ     单相接地阻抗的复数值
返回值：
注意事项：
            zeL = uL/(iL+3i0*K),其中K为零序补偿系数 = (z0-z1)/3*z1

            最多支持电流分支数：3.
            注意电流参数传入的结构
修改记录：
*/
void calc_earth_impedance(std::complex<double> * pV,std::complex<double> *pI,int num_I,int *dir_I,
    std::complex<double> z1, std::complex<double> z0,std::complex<double> *pZ);
#ifdef USE_DFT
/*
函数名：		calc_dft
日期：		2022-07-08
功能：		使用DFT算法计算对应DC、基波、谐波复数值
输入参数：
            n	   周波采样点数量 (1周波数据点数 = 20 / 1000/采样频率)
            k	   需要计算的波形次数，应为0、1、2等对应DC、基波、谐波次
            in	   瞬时值数据点，应满足n个数
输出参数：
            xr	   计算得到的复数实部值
            xi	   计算得到的复数虚部值
返回值：
注意事项：
修改记录：
*/
void calc_dft(int n, int k, double* in, double& xr, double& xi)
{
    for (int i = 1; i <= n; i++)
    {
        xr += in[i - 1] * cos(k * i * 2 * PI / n);
        xi += in[i - 1] * sin(k * i * 2 * PI / n);
    }
    xr = (xr * 2 / n);
    xi = (-xi * 2 / n);
}
/*
函数名：		calc_amplitude
日期：		2022-07-08
功能：		计算复数幅值
输入参数：
            xr	   复数实部值
            xi	   复数虚部值
输出参数：
返回值：
            幅值/sqrt(2)
注意事项：
修改记录：
*/
double calc_amplitude(double xr, double xi)
{
    return sqrt(xr * xr + xi * xi) / sqrt(2);
}
/*
函数名：		calc_phase_360
日期：		2022-07-08
功能：		计算复数相角，0-360度
输入参数：
            xr	   复数实部值
            xi	   复数虚部值
输出参数：
返回值：
            相角
注意事项：
修改记录：
*/
double calc_phase_360(double xr, double xi)
{
    double ang;
    if (xr > 0)
        ang = atan(xi / xr) * 180 / PI;
    else
        ang = (atan(xi / xr) + PI) * 180 / PI;
    if (ang<0)
    {
        ang += 360;
    }
    if (ang>0)
    {
        ang = 360 - ang;
    }

    return ang;
}
#endif
#endif

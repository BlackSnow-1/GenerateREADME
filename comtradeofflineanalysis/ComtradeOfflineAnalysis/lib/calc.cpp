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
#include "calc.h"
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
    , std::complex<double> & L1, std::complex<double> &L2, std::complex<double> &L0)
{
    const std::complex<double> j(0, 1);

    const std::complex<double> a(a_xr, a_xi), b(b_xr, b_xi), c(c_xr, c_xi);

    const double k1 = 120 * PI / 180;
    const double k2 = -120 * PI / 180;

    const std::complex<double> K1 = std::exp(j*k1);
    const std::complex<double> K2 = std::exp(j*k2);

    //正序 （a+k*b+k^2*c)/3 k=e j120 k^2=e -120j
    //负序 （a+k^2*b+k*c)/3 k=e j120 k^2=e -120j
    //零序 （a+b+c)/3
    L1 = (a + K1*b + K2*c) / 3.0;
    L2 = (a + K2*b + K1*c) / 3.0;
    L0 = (a + b + c) / 3.0;
}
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
void calc_seq_with_complex(std::complex<double> *pL,std::complex<double> & L1, std::complex<double> &L2, std::complex<double> &L0)
{
    const std::complex<double> j(0, 1);

    const double k1 = 120 * PI / 180;
    const double k2 = -120 * PI / 180;

    const std::complex<double> K1 = std::exp(j*k1);
    const std::complex<double> K2 = std::exp(j*k2);

    L1 = (pL[0] + K1*pL[1] + K2*pL[2]) / 3.0;
    L2 = (pL[0] + K2*pL[1] + K1*pL[2]) / 3.0;
    L0 = (pL[0] + pL[1] + pL[2]) / 3.0;
}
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
    , std::complex<double> & L1, std::complex<double> &L2, std::complex<double> &L0)
{
    const std::complex<double> j(0, 1);

    const std::complex<double> a = a_amp * sqrt(2)* std::exp((a_ang * PI / 180)*j);
    const std::complex<double> b = b_amp * sqrt(2)* std::exp((b_ang * PI / 180)*j);
    const std::complex<double> c = c_amp * sqrt(2)* std::exp((c_ang* PI / 180)*j);

    const double k1 = 120 * PI / 180;
    const double k2 = -120 * PI / 180;

    const std::complex<double> K1 = std::exp(j*k1);
    const std::complex<double> K2 = std::exp(j*k2);

    //正序 （a+k*b+k^2*c)/3 k=e j120 k^2=e -120j
    //负序 （a+k^2*b+k*c)/3 k=e j120 k^2=e -120j
    //零序 （a+b+c)/3
    L1 = (a + K1*b + K2*c) / 3.0;
    L2 = (a + K2*b + K1*c) / 3.0;
    L0 = (a + b + c) / 3.0;
}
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
void get_complex_amp_ang(std::complex<double> L, double & amp, double & ang)
{
    amp = abs(L) / sqrt(2);
    ang = arg(L) * 180 / PI;
}
void get_complex_amp_ang_1(std::complex<double> L, double & amp, double & ang)
{
    amp = abs(L);
    ang = arg(L) * 180 / PI;
}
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
void get_complex_amp_ang(double xr,double xi, double & amp, double & ang)
{
    amp = sqrt(xr*xr + xi*xi) / sqrt(2);
    ang = 180 * std::atan2(xi,xr) / PI;
}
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
void calc_fft(int N, double * pVar, fftw_complex* complex)
{
    fftw_plan plan;

    plan = fftw_plan_dft_r2c_1d(N, pVar, complex, FFTW_ESTIMATE);

    fftw_execute(plan);
    fftw_destroy_plan(plan);
}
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
void get_wave_base_value(int N, double *pVar, double &xr, double &xi,int type)
{
    fftw_complex* complex;
    complex = fftw_alloc_complex(N / 2 + 1);
    calc_fft(N, pVar, complex);
    if (type == 0)
    {
        xr = -complex[1][1] * 2 / N;
        xi = complex[1][0] * 2 / N;

    }
    else if (type == 1)
    {
        xr = complex[1][0] * 2 / N;
        xi = complex[1][1] * 2 / N;
    }
    fftw_free(complex);
}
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
void calc_wave_value(int N, double *pVar, double *p_amp, double &ang, int type)
{
    fftw_complex* complex;
    complex = fftw_alloc_complex(N / 2 + 1);
    calc_fft(N, pVar, complex);
    for (int n = 0; n < N / 2 + 1; n++)
    {
        double v1;
        if (n == 0)//DC
        {
            v1 = complex[n][0];
            v1 /= N;
        }
        else
        {
            v1 = sqrt(complex[n][0] * complex[n][0] + complex[n][1] * complex[n][1]);
            v1 /= N / 2;
            v1 /= sqrt(2);
        }

        if (n == 1)
        {
            //计算基波相位
            if (type == 0)
            {
                ang = 180 * std::atan2(complex[n][0] , -complex[n][1]) / PI;
            }
            else{
                ang = 180 * std::atan2(complex[n][1], complex[n][0]) / PI;
            }


        }
        p_amp[n] = v1;
    }
    fftw_free(complex);
}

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
double calc_rms_value(int n, double *in)
{
    double ret = 0;
    for (int i = 0; i < n; i++)
    {
        ret += in[i] * in[i];
    }
    ret /= n;
    return sqrt(ret);
}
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
void calc_phase_impedance(std::complex<double> * pV,std::complex<double> *pI,int num_I,std::complex<double> *pZ)
{
    if ((num_I < 1 || num_I>3)||pV==0||pI==0)
        return;
    for (int i = 0; i < 3; i++)
    {
        std::complex<double> I(0,0);
        for (int n = 0; n < num_I; n++)
        {
            I += pI[3 * n+i];
        }
        pZ[i] = pV[i] / I;
    }
}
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
    std::complex<double> z1, std::complex<double> z0,std::complex<double> *pZ)
{
    if ((num_I < 1 || num_I>3)||pV==0||pI==0)
        return;

    std::complex<double> I[3];
    std::complex<double> l1, l2, l0,l(0,0);

    for (int i = 0; i < 3; i++)
    {
        I[i] = std::complex<double>(0, 0);
        for (int n = 0; n < num_I; n++)
        {
            if (dir_I[n] == 1)
                I[i] -= pI[3 * n + i];
            else
                I[i] += pI[3 * n+i];
        }
    }
    //calc_seq_with_complex(I, l1, l2, l0);
    for (int i = 0; i < num_I; i++)
    {
        calc_seq_with_complex(pI+i*3, l1, l2, l0);
        l += l0;
    }
    for (int i = 0; i < 3; i ++)
    {
    //	pZ[i] = pV[i] / (I[i] + l0*(z0 - z1) / z1);
        pZ[i] = pV[i] / (I[i] + l*(z0 - z1) / z1);
    }
}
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

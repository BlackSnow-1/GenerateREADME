#ifndef GLOBALDEFINITION_H
#define GLOBALDEFINITION_H
/*
 * 类名：class StationBasicData
 * 说明：站数据结构体，该结构体是直接从*.cfg及*.dat文件中读取到的的数据
 * 注意事项：该文件为全局性质的文件，其结构插件中亦会使用，但该类中的相关函数的应用仅应在主工程中调用（数据读取），结构体的指针内存的处理不再析构函数中处理，需要自己手动处理
 */
#include <QString>
#include <vector>
#include <QList>
//#include "Interface.h"
using namespace std;
class ChnDataA
{
public:
    int m_nAn;//通道号
    QString m_strChnName;//通道名称
    QString m_strChnPhase;//通道相
    QString m_strChnccbm;//被监视的回路元件
    QString m_strUu;//单位kV V...
    float m_fA;//通道乘数
    float m_fB;//通道偏移加数
    int m_nSkew;//从抽样周期开始后的通道时滞
    int m_nMin;//通道数据值最小值
    int m_nMax;//通道数据值最大值
    float m_fPrimary;//通道电压或电流变换比一次系数
    float m_fSecondary;//二次系数
    int m_nPS;//一次(P)=0或二次（S）=1

    int m_datNum;//dat文件中的采样点数
    int m_datTime;//dat文件中的采样数据
    double *m_pFData;//经过data *a + b 之后的数据的指针
    //
    double m_max;//数据中最大绝对值
    double m_valMax;//数据最大值
    double m_valMin;//数据最小值
 //   struct ProcDatUnit* m_pProcData;//经过数据处理的数据
    ChnDataA():m_nAn(0),m_fA(0),m_fB(0),m_nSkew(0),m_nMin(0),m_nMax(0),m_fPrimary(1),m_fSecondary(1),m_nPS(1),m_max(0),m_valMax(-9999),m_valMin(9999)
    {
        m_pFData = nullptr;
 //       m_pProcData = nullptr;
    }
    ChnDataA(int nAn):m_nAn(nAn),m_fA(0),m_fB(0),m_nSkew(0),m_nMin(0),m_nMax(0),m_fPrimary(1),m_fSecondary(1),m_nPS(1),m_max(0),m_valMax(-9999),m_valMin(9999)
    {
        m_pFData = nullptr;
 //       m_pProcData = nullptr;
    }
    void freeData()
    {
        if(m_pFData)
        {
            free(m_pFData);
            m_pFData = nullptr;
        }
//        if(m_pProcData)
//        {
//            free(m_pProcData);
//            m_pProcData = nullptr;
//        }
    }
    void callocBasicData(size_t size)
    {
        if(m_pFData)
        {
            free(m_pFData);
            m_pFData = nullptr;
        }
        m_pFData = (double*)calloc(sizeof(double),size);
    }
    void GetInfo(const ChnDataA& data)
    {
        m_nAn = data.m_nAn;//通道号
        m_strChnName = data.m_strChnName;//通道名称
        m_strChnPhase = data.m_strChnPhase;//通道相
        m_strChnccbm = data.m_strChnccbm;//被监视的回路元件
        m_strUu = data.m_strUu;//单位kV V...
        m_fA= data.m_fA;//通道乘数
        m_fB= data.m_fB;//通道偏移加数
        m_nSkew = data.m_nSkew;//从抽样周期开始后的通道时滞
        m_nMin = data.m_nMin;//通道数据值最小值
        m_nMax = data.m_nMax;//通道数据值最大值
        m_fPrimary = data.m_fPrimary;//通道电压或电流变换比一次系数
        m_fSecondary = data.m_fSecondary;//二次系数
        m_nPS = data.m_nPS;//一次(P)=0或二次（S）=1

        m_datNum = data.m_datNum;//dat文件中的采样点数
        m_datTime = data.m_datTime;//dat文件中的采样数据
        m_max = data.m_max;
    }
//    void callocProcData(size_t size)
//    {
//        if(m_pProcData)
//        {
//            free(m_pProcData);
//            m_pProcData = nullptr;
//        }
//        m_pProcData = (struct ProcDatUnit*)calloc(sizeof(struct ProcDatUnit),size);
//    }
};

struct DChange {
    int index;
    int val;
    DChange(int idx = 0, int v = 0) : index(idx), val(v) {}
};
class ChnDataD
{
public:
    int m_nDn;//通道号

    QString m_strChnName;//通道名称
    QString m_strChnPhase;//通道相
    QString m_strChnccbm;//被监视的回路元件
    int  m_nState;//通道默认状态值 仅能为 0 或者 1

    int m_datNum;//dat文件中的采样点数
    int m_datTime;//dat文件中的采样数据
    bool m_bChange;//发生变化
    QList<DChange> m_DChangeList;//数字量变化 存储的第一个点不是变化的，而是初始值
    short *m_pBasicData;//文件中的数据的指针
 //   short *m_pProcData;//经过数据处理的数据
    ChnDataD():m_nDn(0),m_datNum(0),m_datTime(0)
    {
        m_bChange = false;
        m_pBasicData = nullptr;
        m_DChangeList.clear();
//        m_pProcData = nullptr;
    }
    ChnDataD(int nDn):m_nDn(nDn),m_datNum(0),m_datTime(0)
    {
        m_pBasicData = nullptr;
//        m_pProcData = nullptr;
    }
    void freeData()//该函数不能在构造或者析构中调用
    {
        if(m_pBasicData)
        {
            free(m_pBasicData);
            m_pBasicData = nullptr;
        }
//        if(m_pProcData)
//        {
//            free(m_pProcData);
//            m_pProcData = nullptr;
//        }
    }
    void callocBasicData(size_t size)
    {
        if(m_pBasicData)
        {
            free(m_pBasicData);
            m_pBasicData = nullptr;
        }
        m_pBasicData = (short*)calloc(sizeof(short),size);
    }
//    void callocProcData(size_t size)
//    {
//        if(m_pProcData)
//        {
//            free(m_pProcData);
//            m_pProcData = nullptr;
//        }
//        m_pProcData = (short*)calloc(sizeof(short),size);
//    }
};
class FreqInfoUnit
{
public:
    int m_nFreq;//频率
    int m_nNum;//点数
    int m_nSideNum;//当前频率下的最后一个点的位置
    int m_nWaveNum;//当前频率下一个周波所包含的点数
};
class ComtradeData
{
public:
    QString m_Str1;//*.cfg文件的第一行第一个字段，根据Comtrade标准，该字段可能不存在,一般为站名或者ID
    QString m_str2;//*.cfg文件的第一行第一个字段，根据Comtrade标准，该字段可能不存在，一般为站名货ID
    int m_nRevyear;//Comtrade 文件的标准修改年分
    int m_nTotalChn;//通道总数量
    int m_nChnA;//模拟通道数量
    int m_nChnD;//数字通道数量
    vector<ChnDataA> ChannelA;
    vector<ChnDataD> ChannelD;
    float m_nLineFreq;//线路频率
    int m_nFreqNum;//频率数量
    vector<FreqInfoUnit> m_FreqInfo;
    int m_nTotalSection;//断面总数 = 所有频率的数量点之和
    QString time1;
    QString time2;
    QString m_strFT;//文件类型 ASICII(asicii)或BINARY(binary)
    float m_fTimeCoeff;//时间系数
    //处理后的数据点每个通道的点数量
    int m_nProcSection;//经过处理后的每个通道断面数
    ComtradeData():m_nTotalChn(0),m_nChnA(0),m_nChnD(0)
    {
       ChannelA.clear();
       ChannelD.clear();
       m_FreqInfo.clear();
    }
    vector<ChnDataA>::iterator GetChnA(int chn)
    {
        if(ChannelA.size() == 0)
            return ChannelA.end();
        for(vector<ChnDataA>::iterator iter = ChannelA.begin();iter != ChannelA.end();++iter)
        {
            if(iter->m_nAn == chn)
                return iter;
        }
        return ChannelA.end();
    }
    int GetChnAIndex(int chn)
    {
        if(ChannelA.size() == 0)
            return -1;
        for(int i = 0;i != ChannelA.size();++i)
        {
            if(ChannelA[i].m_nAn == chn)
                return i;
        }
        return -1;
    }
    vector<ChnDataD>::iterator GetChnD(int chn)
    {
        if(ChannelD.size() == 0)
            return ChannelD.end();
        for(vector<ChnDataD>::iterator iter = ChannelD.begin();iter != ChannelD.end();++iter)
        {
            if(iter->m_nDn == chn)
                return iter;
        }
        return ChannelD.end();
    }
    int GetChnDIndex(int chn)
    {
        if(ChannelD.size() == 0)
            return -1;
        for(int i = 0;i != ChannelD.size();++i)
        {
            if(ChannelD[i].m_nDn == chn)
                return i;
        }
        return -1;
    }
    void freeData()
    {
        for(vector<ChnDataA>::iterator iter= ChannelA.begin();iter != ChannelA.end(); ++iter )
        {
            iter->freeData();
        }
        for(vector<ChnDataD>::iterator iter= ChannelD.begin();iter !=ChannelD.end(); ++ iter )
        {
            iter->freeData();
        }
        ChannelA.clear();
        ChannelD.clear();
        m_FreqInfo.clear();
    }
    void callocBasicData()//该函数必须在计算完m_nTotalSection后调用
    {
        for(vector<ChnDataA>::iterator iter= ChannelA.begin();iter != ChannelA.end(); ++iter )
        {
            iter->callocBasicData(m_nTotalSection);
        }
        size_t Dnl = m_nTotalSection/16;
        if(m_nTotalSection%16 != 0)
            Dnl++;
        for(vector<ChnDataD>::iterator iter= ChannelD.begin();iter !=ChannelD.end(); ++ iter )
        {
            iter->callocBasicData(Dnl);
        }
    }
    int GetTFreq(const int T)//找到该点所在的位置的频率
    {
        for(int i =0;i<m_FreqInfo.size();i++)
        {
            if(T< m_FreqInfo[i].m_nSideNum)
                return m_FreqInfo[i].m_nFreq;
        }
        return -1;
    }
    ~ComtradeData(){}
};

//class StationResult
//{
//public:
//    StationResult(){}
//};

//class Station
//{
//public:
//    QString m_strCRC;
//    StationData data;
//    StationResult result;
//};

#endif // GLOBALDEFINITION_H

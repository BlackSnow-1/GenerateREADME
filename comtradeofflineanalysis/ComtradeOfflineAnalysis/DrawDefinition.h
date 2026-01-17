#ifndef DRAWDEFINITION_H
#define DRAWDEFINITION_H
#include<QString>
#include<QObject>
#include<QStringList>
#include<QList>
#include<QColor>
#include "lib/calc.h"
#include"globaldefinition.h"
#define DEFAULT_WAVE_HEIGHT_A     72.0f
#define DEFAULT_WAVE_HEIGHT_D     32.0f
#define RULER_HEIGHT              35
#define CHN_WIDTH                 66
#define T_HEIGHT                  16
#define SCRBAR_WIDTH              16
#define FONT_HEIGHT               12
#define MAX_FFT                   99
//class ScrollRange
//{
//public:
//    int min;
//    int max;
//    ScrollRange():min(0),max(100)
//    {}
//    int getSize()
//    {
//        int rt = max -min;
//        if(rt<0)
//            rt = 0;
//        return rt;
//    }
//};
class SoftSetting
{
public:
    enum{Chinese=0,English};
    enum{Prev=0,next};
    enum{RectSin=0,RectCos};
    int m_AutoShowD;//打开文件后自动显示开关量事件表
    int m_AutoHideD;//打开文件后自动隐藏没有变位的开关量`
    int m_DftWndMode;
    int m_DftMethod;
    int m_Language;//多语言
    double m_ZeroV;//零飘阈值
    SoftSetting()
    {
        m_AutoShowD = 0;
        m_AutoHideD = 0;
        m_DftWndMode = 0;
        m_DftMethod = 0;
        m_Language = 0;
        m_ZeroV = 0.05;
    }
    void LoadSetting();
    void SaveSetting();
};
extern SoftSetting g_SoftSetting;
class WaveInfo1//
{
public:
    bool m_isShow;
    int m_Chn;
    int m_AorD;
    int m_TitleMid;
    int m_TitleDrawMid;
//    bool m_isShow;
    WaveInfo1():m_isShow(true),m_Chn(-1),m_AorD(-1),m_TitleMid(-10000),m_TitleDrawMid(-10000)/*,m_isShow(false)*/{}
    WaveInfo1(int chn,int aord,bool b):m_isShow(b),m_Chn(chn),m_AorD(aord){}
    bool operator == (const WaveInfo1 &w)
    {
        if(w.m_Chn != m_Chn)
            return false;
        if(w.m_AorD != m_AorD)
            return false;
        return true;
    }
    bool operator !=(const WaveInfo1 &w)
    {
        return !(*this == w);
    }
};
class ChnUnit
{
public:
    int m_Chn;
    int m_AorD;
    QString m_strChn;
    bool m_isShow;
    ChnUnit():m_Chn(-1),m_AorD(-1){m_strChn.clear();}
    ChnUnit(int chn,int aord,const QString& str,bool b):m_Chn(chn),m_AorD(aord),m_strChn(str),m_isShow(b){}
    bool operator == (const ChnUnit &chn)
    {
        if(m_Chn != chn.m_Chn)  return false;
        if(m_AorD != chn.m_AorD) return false;
        return true;
    }
    bool operator != (const ChnUnit &chn)
    {
        return !(*this == chn);
    }
};

class WaveInfo
{
public:
    int m_AorD;//A 0  D 1  2 Uer
    int m_Chn;//曲线所用的通道
    bool m_isShow;//是否展示曲线-初始时的状态
    QString m_strUnit;
    bool m_bYPull;//是否拉伸显示
//    double m_max;//振幅
//    double m_valMax;//数据最大值
//    double m_valMin;//数据最小值
    double m_yBaseStep;//基础振幅单位内所占像素，用来标定单元幅值在绘制区间内所占用的像素点
                        //由于每条曲线默认分配的像素矩形是一致的，但是每条曲线的幅值不一样，所以基础放大比是不同的
    double m_yBaseStepYPull;//Y拉伸下的
    double m_yUserScale;//用户可设置的放大比 会更改曲线整体所占的高度

    QColor m_LineCol;
    WaveInfo():m_AorD(-1),m_Chn(0),m_isShow(true),m_strUnit(""),m_bYPull(false)/*,m_max(0),m_valMax(0),m_valMin(0)*/,
               m_yBaseStep(0),m_yUserScale(0),m_LineCol(255,255,255)
    {
    }
};
class WaveDrawInfo
{
public:
    bool m_isDraw;//是否绘制曲线
    QList<WaveInfo1> m_DrawList;
    double m_yTop;//绘制区域上端绝对
    double m_yMid;//0轴绝对
    double m_yBot;//绘制区域下端绝对

    double m_yTopView;//曲线当前视口的位置，这个变量会在实际绘制过程中实时变化
    double m_yMidView;//0轴在当前视口的位置，这个变量会在实际绘制过程中实时变化
    double m_yBotView;//曲线当前视口的位置，这个变量会在实际绘制过程中实时变化
    WaveDrawInfo():m_isDraw(false),m_yTop(0),m_yMid(0),m_yBot(0),m_yTopView(0),m_yMidView(0),m_yBotView(0)
    {
        m_DrawList.clear();
    }
    void ClearPos0()
    {
        m_yTop = m_yMid = m_yBot  = -3000;
    }
    void ClearPos1()
    {
        m_yTopView = m_yMidView = m_yBotView = -3000;
    }
    bool isEmpty()
    {
        if(m_DrawList.isEmpty())
            return true;
        return false;
    }
    bool isAllHide()
    {
        for(int i = 0;i<m_DrawList.size();i++)
        {
            if(m_DrawList[i].m_isShow == true)
                return false;
        }
        return true;
    }
    int getShowSize()
    {
        int n = 0;
        for(int i = 0;i<m_DrawList.size();i++)
        {
            if(m_DrawList[i].m_isShow)
                n++;
        }
        return n;
    }
};

//class WaveInfoD
//{
//public:
//    int m_nDn;//曲线所用的通道
//    double m_yTop;//绘制区域上端
//    double m_yMid;//Y轴
//    double m_yBot;//绘制区域下端
//    QColor m_LineCol;
//    WaveInfoD():m_nDn(0),m_yTop(0),m_yMid(0),m_yBot(0),m_LineCol(120,240,120,255)
//    {}

//};
class TTime
{
public:
    int hour;
    int min;
    int sec;
    int us;
    double totalMS;
    TTime():hour(0),min(0),sec(0),us(0),totalMS(0){}
    static TTime getTmFromT(const int& T,long long int *pTm);
};
class LabelInfo
{
public:
    bool m_isShow;
    int m_Chn;
    int m_AorD;
//    QString m_strChnName;
    int m_T;
    int m_xAdd;
    int m_yAdd;
    QString m_strInfo;
//    QColor m_Col;
    LabelInfo():m_isShow(true),m_Chn(-1),m_AorD(-1),m_T(-1),m_xAdd(0),m_yAdd(0){}
    bool operator == (const LabelInfo &inf)
    {
        if(
                inf.m_Chn == m_Chn &&
                inf.m_AorD == m_AorD &&
                m_strInfo.compare(inf.m_strInfo) == 0
           )
            return true;
        return false;
    }
    bool operator != (const LabelInfo &inf)
    {
        return !(*this == inf);
    }
};

class ComtradeInfo//一个的文件
{
public:
    QString m_FileName;
    ComtradeData m_Data;
    vector<ChnDataA> m_addList;//附加曲线，附加曲线的AorD值应为2
    QList<WaveInfo> m_WaveList;
    QList<WaveDrawInfo> m_WaveDrawList;
    QList<WaveDrawInfo> m_WaveDrawOrginList;
    QList<LabelInfo> m_LabelInfoList;
//    QList<WaveInfo1> m_WaveOriginalList;
    int m_nT0;//T0时标
    float m_xScale;
    int m_TotalPix;
    long long int *m_pTm;//每个T的时间表
    ComtradeInfo()
    {
        m_xScale = 1.0;
        m_TotalPix= 0;
        m_pTm = nullptr;
    }
    ~ComtradeInfo(){if(m_pTm){free(m_pTm);m_pTm = nullptr;}}
    void GetWaveInfo();
    void InitWaveDrawInfoOrigin();
    bool AddWaveInfo(ChnDataA &chn);//添加用户创建曲线信息的函数
    bool AddWaveInfo(int index,ChnDataA &chn,QColor col);//在指定位置,添加用户创建曲线信息的函数
    void SetPos();
    bool SetStep(WaveInfo &waveinfo);
    bool SetStep(int chn,int aord);
    bool SetLineShow(int chn,int aord,bool b);
    bool GetLineShow(int chn,int aord);
    int RemoveLineShow(int chn,int aord);
    bool AddLineShow(int index,int chn,int aord);
    int InsertLineShow(int index,int chn,int aord);
    QList<WaveDrawInfo>::iterator GetLineShowIndexIter(int chn,int aord);
    int GetLineShowIndex(int chn,int aord);
    QList<WaveInfo>::iterator GetWaveUnit(int chn,int AorD);
    int GetWaveUnitIndex(int chn,int AorD);
    vector<ChnDataA>::iterator GetAddList(int chn);
    int GetAddListIndex(int chn);
    int GetAorDFromChn02(int chn);//该函数仅用于模拟通道的aord获取，不适用与数字通道，不是0 就是2 返回-1 错误
    void RemoveItem(int chn,int AorD);
    void SetYPull(bool bYPull);
    bool SetYPull(int chn,int AorD,bool bYPull);
    void HideUnShiftD();
    void FreeData();
    static double GetSfromP(double pVal,double coefP,double coefS);//从一次值转换为二次值
    static double GetPfromS(double sVal,double coefP,double coefS);//从二次值转换为1次值
};
int GetNextID(ComtradeInfo *pInfo);
int GetCalPoint(ComtradeInfo *pInfo,const int T,double *pBase,int num,double* p);
double* GetCalPoint1(ComtradeInfo *pInfo,const int T,double *pBase,int num);
double getAngle(double ang);
int CheckType(QString str); // 0 V  1 A -1 UnKnow
int CheckPhase(QString str);
void GetCompensate(std::complex<double> in,int rT,int wT,std::complex<double>& out);
int GetTFromTime(QString &strTst,QString &strTcur,int totalSection,long long int* pTm);
bool Messagebox(QString title,QString text);
#endif // DRAWDEFINITION_H

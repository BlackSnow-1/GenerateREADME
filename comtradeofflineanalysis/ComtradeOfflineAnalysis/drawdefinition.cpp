#include"DrawDefinition.h"
#include<QColor>
#include<QDebug>
#include <QMessageBox>
#include <QPushButton>
#include <QSettings>
SoftSetting g_SoftSetting;

void SoftSetting::LoadSetting() {
    QSettings settings("SoftSet.ini", QSettings::IniFormat);
    settings.beginGroup("SoftSet");
    m_AutoShowD = settings.value("AutoShowD").toInt();
    m_AutoHideD = settings.value("AutoHideD").toInt();
    m_DftWndMode = settings.value("DFTWndMode").toInt();
    m_DftMethod = settings.value("DFTMethod").toInt();
    m_Language = settings.value("Language").toInt();
    m_ZeroV = settings.value("ZeroV").toDouble();
    settings.endGroup();
}

void SoftSetting::SaveSetting() {
    QSettings settings("SoftSet.ini", QSettings::IniFormat);
    settings.clear();
    settings.beginGroup("SoftSet");
    settings.setValue("AutoShowD", m_AutoShowD);
    settings.setValue("AutoHideD", m_AutoHideD);
    settings.setValue("DFTWndMode", m_DftWndMode);
    settings.setValue("DFTMethod", m_DftMethod);
    settings.setValue("Language", m_Language);
    settings.setValue("ZeroV", m_ZeroV);

    //            double m_ZeroP;//零飘阈值比率
    //            double m_ZeroV;//零飘阈值
    settings.endGroup();
}

//WaveInfo& WaveInfo::operator = (const WaveInfo& info)
//{
////    nt m_Chn;//曲线所用的通道
////        int m_AorD;//曲线所用的是模拟还是数字通道
////        double m_max;//振幅
////        double m_yBaseScale;//基础振幅放大比，该放大比用来标定单元幅值在绘制区间内所占用的像素点
////                            //由于每条曲线默认分配的像素矩形是一致的，但是每条曲线的幅值不一样，所以基础放大比是不同的
////        double m_yUserScale;//用户可设置的放大比 会更改曲线整体所占的高度
////        double m_yTop;//绘制区域上端
////        double m_yMid;//Y轴
////        double m_yBot;//绘制区域下端
////        QColor m_LineCol;
//    m_Chn = info.m_Chn;

//}
TTime TTime::getTmFromT(const int &T, long long int *pTm) {
    long long int tm = pTm[T];
    TTime tt;
    tt.us = tm % 1000000;
    tt.sec = (tm / 1000000) % 60;
    tt.min = ((tm / 1000000) / 60) % 60;
    tt.hour = (((tm / 1000000)) / 60) / 60;
    tt.totalMS = (double) tm / 1000.0;
    return tt;
}

QList<WaveInfo>::iterator ComtradeInfo::GetWaveUnit(int chn, int AorD) {
    if (m_WaveList.empty())
        return m_WaveList.end();
    for (QList<WaveInfo>::iterator iter = m_WaveList.begin(); iter != m_WaveList.end(); ++iter) {
        if (iter->m_Chn == chn && iter->m_AorD == AorD)
            return iter;
    }
    return m_WaveList.end();
}

int ComtradeInfo::GetWaveUnitIndex(int chn, int AorD) {
    if (m_WaveList.empty())
        return -1;
    for (int i = 0; i < m_WaveList.size(); i++) {
        if (m_WaveList[i].m_Chn == chn && m_WaveList[i].m_AorD == AorD)
            return i;
    }
    return -1;
}

vector<ChnDataA>::iterator ComtradeInfo::GetAddList(int chn) {
    if (m_addList.empty())
        return m_addList.end();
    for (vector<ChnDataA>::iterator iter = m_addList.begin(); iter != m_addList.end(); ++iter) {
        if (iter->m_nAn == chn)
            return iter;
    }
    return m_addList.end();
}

int ComtradeInfo::GetAddListIndex(int chn) {
    if (m_addList.empty())
        return -1;
    for (int i = 0; i < m_addList.size(); i++) {
        if (m_addList[i].m_nAn == chn)
            return i;
    }
    return -1;
}

void ComtradeInfo::RemoveItem(int chn, int AorD) {
    if (m_WaveList.empty())
        return;
    for (int i = 0; i < m_WaveList.size(); i++) {
        if (chn == m_WaveList[i].m_Chn && AorD == m_WaveList[i].m_AorD) {
            m_WaveList.removeAt(i);
            return;
        }
    }
}

void ComtradeInfo::SetYPull(bool bYPull) {
    for (int i = 0; i < m_WaveList.size(); i++) {
        m_WaveList[i].m_bYPull = bYPull;
    }
}

bool ComtradeInfo::SetYPull(int chn, int AorD, bool bYPull) {
    QList<WaveInfo>::iterator iter = GetWaveUnit(chn, AorD);
    if (iter == m_WaveList.end())
        return false;
    iter->m_bYPull = bYPull;
    return true;
}

void ComtradeInfo::HideUnShiftD() {
    for (int i = 0; i < m_Data.m_nChnD; i++) {
        QList<WaveInfo>::iterator iter = GetWaveUnit(m_Data.ChannelD[i].m_nDn, 1);
        if (m_Data.ChannelD[i].m_bChange) {
            iter->m_isShow = true;
        } else {
            iter->m_isShow = false;
        }
    }
}

void ComtradeInfo::FreeData() {
    m_Data.freeData();
    for (vector<ChnDataA>::iterator iter = m_addList.begin(); iter != m_addList.end(); ++iter) {
        iter->freeData();
    }
    if (m_pTm) {
        free(m_pTm);
        m_pTm = nullptr;
    }
}

bool ComtradeInfo::AddWaveInfo(ChnDataA &chn) {
    for (int i = 0; i < m_WaveList.size(); i++) {
        if (m_WaveList[i].m_AorD == 2 && m_WaveList[i].m_Chn == chn.m_nAn)
            return false;
    }
    WaveInfo tmp;
    tmp.m_AorD = 2;
    tmp.m_Chn = chn.m_nAn;
    tmp.m_strUnit = chn.m_strUu;
    tmp.m_yBaseStep = (double) (DEFAULT_WAVE_HEIGHT_A - 2) / (2.0f * chn.m_max);
    double tmp1 = fabs(chn.m_valMax) > fabs(chn.m_valMin) ? fabs(chn.m_valMax) : fabs(chn.m_valMin);
    tmp.m_yBaseStepYPull = (double) (DEFAULT_WAVE_HEIGHT_A - 2) / (2.0f * tmp1);
    tmp.m_yUserScale = 1.0f;
    tmp.m_LineCol = QColor(Qt::yellow);
    m_WaveList.push_back(tmp);
    //    m_WaveOriginalList.push_back(WaveInfo1(tmp.m_Chn,tmp.m_AorD));
    return true;
}

bool ComtradeInfo::AddWaveInfo(int index, ChnDataA &chn, QColor col) {
    for (int i = 0; i < m_WaveList.size(); i++) {
        if (m_WaveList[i].m_AorD == 2 && m_WaveList[i].m_Chn == chn.m_nAn)
            return false;
    }
    WaveInfo tmp;
    tmp.m_AorD = 2;
    tmp.m_Chn = chn.m_nAn;
    tmp.m_strUnit = chn.m_strUu;

    tmp.m_yBaseStep = (double) (DEFAULT_WAVE_HEIGHT_A - 2) / (2.0f * chn.m_max);
    double tmp1 = fabs(chn.m_valMax) > fabs(chn.m_valMin) ? fabs(chn.m_valMax) : fabs(chn.m_valMin);
    tmp.m_yBaseStepYPull = (double) (DEFAULT_WAVE_HEIGHT_A - 2) / (2.0f * tmp1);
    tmp.m_yUserScale = 1.0f;
    tmp.m_LineCol = col;
    if (index >= m_WaveList.size())
        m_WaveList.push_back(tmp);
    else
        m_WaveList.insert(index, tmp);
    //    m_WaveOriginalList.push_back(WaveInfo1(tmp.m_Chn,tmp.m_AorD));
    return true;
}

bool ComtradeInfo::SetStep(WaveInfo &waveinfo) {
    if (waveinfo.m_AorD == 0) {
        vector<ChnDataA>::iterator iter = m_Data.GetChnA(waveinfo.m_Chn);
        if (iter == m_Data.ChannelA.end())
            return false;
        waveinfo.m_yBaseStep = (double) (DEFAULT_WAVE_HEIGHT_A - 2) / (2.0f * iter->m_max);
        double tmp1 = fabs(iter->m_valMax) > fabs(iter->m_valMin) ? fabs(iter->m_valMax) : fabs(iter->m_valMin);
        waveinfo.m_yBaseStepYPull = (double) (DEFAULT_WAVE_HEIGHT_A - 2) / (2.0f * tmp1);
    } else if (waveinfo.m_AorD == 2) {
        vector<ChnDataA>::iterator iter = GetAddList(waveinfo.m_Chn);
        if (iter == m_addList.end())
            return false;
        waveinfo.m_yBaseStep = (double) (DEFAULT_WAVE_HEIGHT_A - 2) / (2.0f * iter->m_max);
        double tmp1 = fabs(iter->m_valMax) > fabs(iter->m_valMin) ? fabs(iter->m_valMax) : fabs(iter->m_valMin);
        waveinfo.m_yBaseStepYPull = (double) (DEFAULT_WAVE_HEIGHT_A - 2) / (2.0f * tmp1);
    } else if (waveinfo.m_AorD == 1) {
        waveinfo.m_yBaseStep = DEFAULT_WAVE_HEIGHT_A / 4.0f;
    }
    return true;
}

bool ComtradeInfo::SetStep(int chn, int aord) {
    QList<WaveInfo>::iterator iterWave = GetWaveUnit(chn, aord);
    if (iterWave == m_WaveList.end())
        return false;
    if (iterWave->m_AorD == 0) {
        vector<ChnDataA>::iterator iter = m_Data.GetChnA(iterWave->m_Chn);
        if (iter == m_Data.ChannelA.end())
            return false;
        iterWave->m_yBaseStep = (double) (DEFAULT_WAVE_HEIGHT_A - 2) / (2.0f * iter->m_max);
        double tmp1 = fabs(iter->m_valMax) > fabs(iter->m_valMin) ? fabs(iter->m_valMax) : fabs(iter->m_valMin);
        iterWave->m_yBaseStepYPull = (double) (DEFAULT_WAVE_HEIGHT_A - 2) / (2.0f * tmp1);
    } else if (iterWave->m_AorD == 2) {
        vector<ChnDataA>::iterator iter = GetAddList(iterWave->m_Chn);
        if (iter == m_addList.end())
            return false;
        iterWave->m_yBaseStep = (double) (DEFAULT_WAVE_HEIGHT_A - 2) / (2.0f * iter->m_max);
        double tmp1 = fabs(iter->m_valMax) > fabs(iter->m_valMin) ? fabs(iter->m_valMax) : fabs(iter->m_valMin);
        iterWave->m_yBaseStepYPull = (double) (DEFAULT_WAVE_HEIGHT_A - 2) / (2.0f * tmp1);
    } else if (iterWave->m_AorD == 1) {
        iterWave->m_yBaseStep = DEFAULT_WAVE_HEIGHT_A / 4.0f;
    }
    return true;
}

void ComtradeInfo::GetWaveInfo() {
    QColor col[4] = {QColor(Qt::yellow), QColor(Qt::green), QColor(Qt::red), QColor(130, 130, 255/*Qt::blue*/)};
    for (int i = 0; i < m_Data.m_nChnA; i++) {
        WaveInfo tmp;
        tmp.m_AorD = 0;
        tmp.m_Chn = m_Data.ChannelA[i].m_nAn;
        tmp.m_strUnit = m_Data.ChannelA[i].m_strUu;

        tmp.m_yBaseStep = (double) (DEFAULT_WAVE_HEIGHT_A - 2) / (2.0f * m_Data.ChannelA[i].m_max);
        double tmp1 = fabs(m_Data.ChannelA[i].m_valMax) > fabs(m_Data.ChannelA[i].m_valMin)
                          ? fabs(m_Data.ChannelA[i].m_valMax)
                          : fabs(m_Data.ChannelA[i].m_valMin);
        tmp.m_yBaseStepYPull = (double) (DEFAULT_WAVE_HEIGHT_A - 2) / (2.0f * tmp1);
        tmp.m_yUserScale = 1.0f;
        if (m_Data.ChannelA[i].m_strChnPhase.compare("A", Qt::CaseInsensitive) == 0)
            tmp.m_LineCol = col[0];
        else if (m_Data.ChannelA[i].m_strChnPhase.compare("B", Qt::CaseInsensitive) == 0)
            tmp.m_LineCol = col[1];
        else if (m_Data.ChannelA[i].m_strChnPhase.compare("C", Qt::CaseInsensitive) == 0)
            tmp.m_LineCol = col[2];
        else if (m_Data.ChannelA[i].m_strChnPhase.compare("N", Qt::CaseInsensitive) == 0)
            tmp.m_LineCol = col[3];
        else
            tmp.m_LineCol = col[i % 4];
        m_WaveList.push_back(tmp);
        //        m_WaveOriginalList.push_back(WaveInfo1(tmp.m_Chn,tmp.m_AorD));
    }
    for (int i = 0; i < m_Data.m_nChnD; i++) {
        WaveInfo tmp;
        tmp.m_AorD = 1;
        tmp.m_Chn = m_Data.ChannelD[i].m_nDn;
        tmp.m_yBaseStep = DEFAULT_WAVE_HEIGHT_A / 4.0f;
        tmp.m_yUserScale = 1;
        if (m_Data.ChannelD[i].m_bChange)
            tmp.m_LineCol = QColor(255, 0, 127, 255);
        else
            tmp.m_LineCol = QColor(100, 255, 255, 255);
        m_WaveList.push_back(tmp);
        //        m_WaveOriginalList.push_back(WaveInfo1(tmp.m_Chn,tmp.m_AorD));
    }
    InitWaveDrawInfoOrigin();
    m_WaveDrawList = m_WaveDrawOrginList;
    m_pTm = (long long int *) calloc(m_Data.m_nTotalSection, sizeof(long long int)); //定义每个T的时间表
    memset(m_pTm, 0, sizeof(long long int) * m_Data.m_nTotalSection);
    int index = 0;
    double oldval = 0;
    for (int i = 0; i < m_Data.m_nFreqNum; i++) {
        for (int j = 0; j < m_Data.m_FreqInfo.at(i).m_nNum; j++) {
            if (index == 0) {
                m_pTm[index] = oldval = 0;
            } else {
                oldval/*m_pTm[index]*/ = oldval/*m_pTm[index-1]*/ + (double) 1000000.0f / (double) (m_Data.m_FreqInfo.
                                             at(i).m_nFreq);
                m_pTm[index] = oldval;
            }
            index++;
        }
    }
    m_nT0 = GetTFromTime(m_Data.time1, m_Data.time2, m_Data.m_nTotalSection, m_pTm);
    qDebug() << m_nT0;
}

void ComtradeInfo::InitWaveDrawInfoOrigin() {
    m_WaveDrawOrginList.clear();
    for (int i = 0; i < m_WaveList.size(); i++) {
        WaveDrawInfo tmp;
        tmp.m_DrawList.push_back(WaveInfo1(m_WaveList[i].m_Chn, m_WaveList[i].m_AorD, m_WaveList[i].m_isShow));
        m_WaveDrawOrginList.push_back(tmp);
    }
}

bool ComtradeInfo::SetLineShow(int chn, int aord, bool b) {
    for (int i = 0; i < m_WaveDrawList.size(); i++) {
        for (int j = 0; j < m_WaveDrawList[i].m_DrawList.size(); j++) {
            if (m_WaveDrawList[i].m_DrawList[j].m_Chn == chn && m_WaveDrawList[i].m_DrawList[j].m_AorD == aord) {
                m_WaveDrawList[i].m_DrawList[j].m_isShow = b;
                return true;
            }
        }
    }
    return false;
}

int ComtradeInfo::RemoveLineShow(int chn, int aord) {
    int k = -1;
    for (int i = 0; i < m_WaveDrawList.size(); i++) {
        for (int j = 0; j < m_WaveDrawList[i].m_DrawList.size(); j++) {
            if (m_WaveDrawList[i].m_DrawList[j].m_Chn == chn && m_WaveDrawList[i].m_DrawList[j].m_AorD == aord) {
                m_WaveDrawList[i].m_DrawList.removeAt(j);
                k = i;
                break;
            }
        }
        if (m_WaveDrawList[i].isEmpty())
            m_WaveDrawList.removeAt(i);
    }
    return k;
}

bool ComtradeInfo::AddLineShow(int index, int chn, int aord) {
    if (index >= m_WaveDrawList.size() || index < 0)
        return false;
    for (int i = 0; i < m_WaveDrawList[index].m_DrawList.size(); i++) {
        if (m_WaveDrawList[index].m_DrawList[i].m_Chn == chn && m_WaveDrawList[index].m_DrawList[i].m_AorD == aord)
            return false;
    }
    m_WaveDrawList[index].m_DrawList.push_back(WaveInfo1(chn, aord, true));
    return true;
}

int ComtradeInfo::InsertLineShow(int index, int chn, int aord) {
    if (index < 0)
        return -1;
    WaveDrawInfo tmp;
    tmp.m_DrawList.push_back(WaveInfo1(chn, aord, true));
    if (index >= m_WaveDrawList.size()) {
        m_WaveDrawList.push_back(tmp);
        return m_WaveDrawList.size() - 1;
    } else {
        m_WaveDrawList.insert(index, tmp);
        return index;
    }
    return -1;
}

bool ComtradeInfo::GetLineShow(int chn, int aord) {
    for (int i = 0; i < m_WaveDrawList.size(); i++) {
        for (int j = 0; j < m_WaveDrawList[i].m_DrawList.size(); j++) {
            if (m_WaveDrawList[i].m_DrawList[j].m_Chn == chn && m_WaveDrawList[i].m_DrawList[j].m_AorD == aord) {
                return m_WaveDrawList[i].m_DrawList[j].m_isShow;
            }
        }
    }
    return false;
}

int ComtradeInfo::GetAorDFromChn02(int chn) //该函数仅用于模拟通道的aord获取，不适用与数字通道，不是0 就是2 返回-1 错误
{
    for (int i = 0; i < m_Data.m_nChnA; i++) {
        if (m_Data.ChannelA[i].m_nAn == chn)
            return 0;
    }
    for (int i = 0; i < m_addList.size(); i++) {
        if (m_addList[i].m_nAn == chn)
            return 2;
    }
    return -1;
}

QList<WaveDrawInfo>::iterator ComtradeInfo::GetLineShowIndexIter(int chn, int aord) {
    if (m_WaveDrawList.empty()) {
        return m_WaveDrawList.end();
    }
    for (QList<WaveDrawInfo>::iterator iter = m_WaveDrawList.begin(); iter != m_WaveDrawList.end(); ++iter) {
        for (int j = 0; j < iter->m_DrawList.size(); j++) {
            if (iter->m_DrawList[j].m_Chn == chn && iter->m_DrawList[j].m_AorD == aord)
                return iter;
        }
    }
    return m_WaveDrawList.end();
}

int ComtradeInfo::GetLineShowIndex(int chn, int aord) {
    for (int i = 0; i < m_WaveDrawList.size(); i++) {
        for (int j = 0; j < m_WaveDrawList[i].m_DrawList.size(); j++) {
            if (m_WaveDrawList[i].m_DrawList[j].m_Chn == chn && m_WaveDrawList[i].m_DrawList[j].m_AorD == aord)
                return i;
        }
    }
    return -1;
}

void ComtradeInfo::SetPos() {
    if (m_WaveList.size() <= 0)
        return;
    m_TotalPix = 0;

    int hu = FONT_HEIGHT + 2;
    int defaultSZ = DEFAULT_WAVE_HEIGHT_A / hu;
    int ylstbot = 0;
    //删除空的或者全部隐藏的队列
    int sz = m_WaveDrawList.size();
    for (int i = 0; i < m_WaveDrawList.size(); i++) {
        if (m_WaveDrawList[i].isEmpty()) {
            m_WaveDrawList.removeAt(i);
            i--;
        }
    }
    for (int i = 0; i < m_WaveDrawList.size(); i++) {
        int sz = m_WaveDrawList[i].getShowSize();
        int h1 = DEFAULT_WAVE_HEIGHT_A > hu * sz + 10 ? DEFAULT_WAVE_HEIGHT_A : hu * sz + 10;
        if (!m_WaveDrawList[i].isAllHide()) {
            m_WaveDrawList[i].m_yTop = ylstbot;
            m_WaveDrawList[i].m_yBot = ylstbot + h1;
            m_WaveDrawList[i].m_yMid = ylstbot + h1 / 2;
            ylstbot += h1;
            for (int j = 0; j < m_WaveDrawList[i].m_DrawList.size(); j++) {
                int yst1 = m_WaveDrawList[i].m_yMid - sz * hu / 2 + hu / 2;
                m_WaveDrawList[i].m_DrawList[j].m_TitleMid = yst1 + j * hu;
            }
            m_TotalPix += h1;
        } else {
            m_WaveDrawList[i].m_yTop = -10000;
            m_WaveDrawList[i].m_yBot = -10000;
            m_WaveDrawList[i].m_yMid = -10000;
            for (int j = 0; j < m_WaveDrawList[i].m_DrawList.size(); j++) {
                m_WaveDrawList[i].m_DrawList[j].m_TitleMid = -10000;;
            }
        }
    }
    return;
}

double ComtradeInfo::GetSfromP(double pVal, double coefP, double coefS) //从一次值转换为二次值
{
    return pVal * coefS / coefP;
    //    return p * m_Data.m_nProcSection
}

double ComtradeInfo::GetPfromS(double sVal, double coefP, double coefS) //从二次值转换为1次值
{
    //    qDebug()<<sVal<<coefP<<coefS;
    return sVal * coefP / coefS;
}

int GetCalPoint(ComtradeInfo *pInfo, const int T, double *pBase, int num, double *p) {
    //    int wavNum = num;
    int sidePoint = 0;
    for (int i = 0; i < pInfo->m_Data.m_nFreqNum; i++) {
        if (T < pInfo->m_Data.m_FreqInfo[i].m_nSideNum) {
            //            wavNum = pInfo->m_Data.m_FreqInfo[i].m_nFreq/pInfo->m_Data.m_nLineFreq;
            sidePoint = pInfo->m_Data.m_FreqInfo[i].m_nSideNum;
            break;
        }
    }
    //    if(wavNum == 0 || sidePoint == 0)
    //        return -1;
    //    num = wavNum;
    if (!p) return -1;
    int sideT = 0;
    if (sidePoint - T < num)
        sideT = sidePoint - num;
    else
        sideT = T;
    for (int i = 0; i < num; i++) {
        p[i] = pBase[sideT + i];
    }
    return sideT;
}

double *GetCalPoint1(ComtradeInfo *pInfo, const int T, double *pBase, int num) {
    int sidePoint = 0;
    for (int i = 0; i < pInfo->m_Data.m_nFreqNum; i++) {
        if (T < pInfo->m_Data.m_FreqInfo[i].m_nSideNum) {
            //            wavNum = pInfo->m_Data.m_FreqInfo[i].m_nFreq/pInfo->m_Data.m_nLineFreq;
            sidePoint = pInfo->m_Data.m_FreqInfo[i].m_nSideNum;
            break;
        }
    }
    int sideT = 0;
    if (sidePoint - T < num)
        sideT = sidePoint - num;
    else
        sideT = T;
    return pBase + sideT;
}

double getAngle(double ang) {
    double val = ang;
    while (val >= 180.0f) {
        val -= 360.0;
    }
    while (val < -180) {
        val += 360.0;
    }
    return val;
}

int CheckType(QString str) // 0 V  1 A -1 UnKnow
{
    if (str.compare("V", Qt::CaseInsensitive) == 0 || 0 == str.compare("kV", Qt::CaseInsensitive))
        return 0;
    if (str.compare("A", Qt::CaseInsensitive) == 0 || 0 == str.compare("kA", Qt::CaseInsensitive))
        return 1;
    return -1;
}

int CheckPhase(QString str) {
    if (str.compare("A", Qt::CaseInsensitive) == 0)
        return 0;
    if (str.compare("B", Qt::CaseInsensitive) == 0)
        return 1;
    if (str.compare("C", Qt::CaseInsensitive) == 0)
        return 2;
    if (str.compare("N", Qt::CaseInsensitive) == 0)
        return 3;
    return -1;
}

void GetCompensate(std::complex<double> in, int rT, int wT, std::complex<double> &out) //后补偿
{
    double val, ang;
    get_complex_amp_ang_1(in, val, ang);
    double angadd = rT * 360.0 / wT;
    ang += angadd;
    ang = getAngle(ang);
    //out._Val[0] = val*cos(ang*PI/180.0);
    // out._Val[1] = val*sin(ang*PI/180.0);
    out = std::complex<double>(val * cos(ang * PI / 180.0), val * sin(ang * PI / 180.0));
}

int GetNextID(ComtradeInfo *pInfo) {
    int nextID = -1000;
    for (int i = 0; i < pInfo->m_WaveList.size(); i++) {
        if (nextID < pInfo->m_WaveList[i].m_Chn)
            nextID = pInfo->m_WaveList[i].m_Chn;
    }
    nextID++;
    return nextID;
}

int GetUsFromStr(QString &str, time_t &totalSec, int &totalUsec) {
    //格式20/10/2004,11:07:42.000000
    QStringList strList = str.split(",");
    if (strList.size() != 2)
        return -1;
    QStringList strList1 = strList[0].split("/");
    if (strList1.size() != 3)
        return -1;
    int day = strList1[0].toInt() - 1;
    int month = strList1[1].toInt() - 1;
    int year = strList1[2].toInt();

    QStringList strList2 = strList[1].split(":");
    if (strList2.size() != 3)
        return -1;
    int hour = strList2[0].toInt();
    int min = strList2[1].toInt();
    int sec = 0;
    int us = 0;
    if (strList2[2].contains(".")) {
        QStringList strList3 = strList2[2].split(".");
        if (strList3.size() != 2)
            return -1;
        sec = strList3[0].toInt();
        if (strList3[1].size() == 3) {
            us = strList3[1].toInt();
            us *= 1000;
        } else if (strList3[1].size() == 6) {
            us = strList3[1].toInt();
        } else
            us = 0;
    } else {
        sec = strList2[2].toInt();
        us = 0;
    }

    tm t_tm;
    t_tm.tm_year = year - 1900;
    t_tm.tm_mon = month - 1;
    t_tm.tm_mday = day;
    t_tm.tm_hour = hour;
    t_tm.tm_min = min;
    t_tm.tm_sec = sec;

    time_t timer = mktime(&t_tm);
    totalSec = mktime(&t_tm);
    totalUsec = us;
    return 0;
}

int GetTFromTime(QString &strTst, QString &strTcur, int totalSection, long long int *pTm) {
    if (pTm == nullptr)
        return -1;
    time_t stSec, curSec;
    int stUs, curUs;
    if (GetUsFromStr(strTst, stSec, stUs) == -1) {
        return -1;
    }
    long long int stTotal = stSec * 1000000 + stUs;
    if (GetUsFromStr(strTcur, curSec, curUs) == -1) {
        return -1;
    }
    long long int curTotal = curSec * 1000000 + curUs;

    long long int subtractTime = curTotal - stTotal;
    for (int i = 0; i < totalSection; i++) {
        if (i == 0) {
            if (subtractTime == pTm[0])
                return 0;
        } else if (i == totalSection - 1) {
            if (subtractTime == pTm[totalSection - 1])
                return i;
        } else {
            if (subtractTime == pTm[i] || (subtractTime > pTm[i - 1] && subtractTime < pTm[i + 1])) {
                //                bool b1 = subtractTime == pTm[i];
                //                bool b2 = subtractTime > pTm[i-1]&& subtractTime < pTm[i+1];
                //                qDebug()<<b1<<b2<<i;
                return i;
            }
        }
    }
    return -1;
}

bool Messagebox(QString title, QString text) {
    QMessageBox box(QMessageBox::Warning, title, text);

    // 1. 直接使用 addButton 添加自定义文本的按钮，并绑定对应的角色
    QAbstractButton *okBtn = box.addButton(QObject::tr("OK"), QMessageBox::AcceptRole);
    QAbstractButton *cancelBtn = box.addButton(QObject::tr("Cancel"), QMessageBox::RejectRole);
    // 2. 执行对话框
    box.exec();

    // 3. 通过判断用户实际点击的是哪个按钮指针来返回结果
    if (box.clickedButton() == okBtn) {
        return true;
    }

    if (box.clickedButton() == cancelBtn) {
        return false;
    }
    return false;
}

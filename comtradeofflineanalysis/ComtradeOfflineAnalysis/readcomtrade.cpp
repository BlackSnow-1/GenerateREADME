//#include "globaldefinition.h"
//#include <string.h>
//#include "readcomtrade.h"
//#include <QString>
//#include <QVector>
//#include <QFile>
//#include <QDebug>
//#include <QTextCodec>
//#include <QDataStream>
//#include <QtDebug>
//#include <QFileInfo>
////ComtradeData gComtradeData;//读取Comtrade文件用的结构体
//void getline(QFile &file,QStringList &data,bool split=true);



//bool isFileExists_fopen(QString name)
//{
//    QFileInfo info(name);
//    if (info.isFile())
//    {
//        return true;
//    } else
//    {
//        return false;
//    }
//}
//void getline(QFile &file,QStringList &data,bool split)
//{
//    char tmpData[1024];
//    qint64 len = file.readLine(tmpData,1024);
////    qDebug()<<tmpData;
//    QTextCodec *codec = QTextCodec::codecForName("GBK");
//    QString str = codec->toUnicode(tmpData);
//    str.replace("\n","\0");
//    if(split)
//       data =str.split(QString(","));
//    else
//       data<<str;
//}

//struct errunit ReadCFG(ComtradeData *pComtradeData,const QString &path)
//{
//    QFile file(path);
//    if(!file.open(QIODevice::Text|QIODevice::ReadOnly))
//    {
//        return  errunit(_err_nofile,"File error Open *.cfg");
//    }


////    FILE *fp = fopen(path,"rt");
//    QStringList strData;
//    strData.clear();

//    //第一行
//    getline(file,strData);
////    if(strData.size() != 3)
////    {
////        file.close();
////        return errunit(_err_lostline,"bad topline");
////    }
//    if(strData.size() >=1)
//        pComtradeData->m_Str1 = strData[0];//站编号
//    if(strData.size() >=2)
//        pComtradeData->m_str2 = strData[1];//站名称
//    if(strData.size() >=3)
//        pComtradeData->m_nRevyear = atoi(strData[2].toStdString().c_str());//标准修改年份
//    //通道信息
//    strData.clear();
//    getline(file,strData);
//    if(strData.size() != 3)
//    {
//        file.close();
//        return errunit(_err_lostline,"bad channelline");
//    }
//    pComtradeData->m_nTotalChn = atoi(strData.at(0).toStdString().c_str());
//    pComtradeData->m_nChnA = atoi(strData.at(1).toStdString().c_str());
//    pComtradeData->m_nChnD = atoi(strData.at(2).toStdString().c_str());
//    if(pComtradeData->m_nChnA+pComtradeData->m_nChnD != pComtradeData->m_nTotalChn)
//    {
//        file.close();
//        return errunit(_err_lostline,"bad channelline");
//    }
//    for(int i = 0;i<pComtradeData->m_nChnA;i++)
//    {
//        strData.clear();
//        getline(file,strData);
//        int An =1;
//        if(strData.size()>=1)
//            An = atoi(strData.at(0).toStdString().c_str());
////        if(An != i+1)
////        {
////            file.close();
////            return errunit(_err_badAnline,"bad An channelline: bad ID");
////        }
//        ChnDataA tmp;//只能实例插入队列，不能再该临时变量里处理指针
//        pComtradeData->ChannelA.push_back(tmp);
//        vector<ChnDataA>::iterator iter = pComtradeData->ChannelA.end()-1;
//        iter->m_nAn = An;
//        if(strData.size()>=2)
//            iter->m_strChnName = strData.at(1);
//        if(strData.size()>=3)
//            iter->m_strChnPhase = strData.at(2);
//        if(strData.size()>=4)
//            iter->m_strChnccbm = strData.at(3);
//        if(strData.size()>=5)
//            iter->m_strUu = strData.at(4).toStdString().c_str();
//        if(strData.size()>=6)
//            iter->m_fA = atof(strData.at(5).toStdString().c_str());
//        if(strData.size()>=7)
//            iter->m_fB = atof(strData.at(6).toStdString().c_str());
//        if(strData.size()>=8)
//            iter->m_nSkew = atoi(strData.at(7).toStdString().c_str());
//        if(strData.size()>=9)
//            iter->m_nMin = atoi(strData.at(8).toStdString().c_str());
//        if(strData.size()>=10)
//            iter->m_nMax = atoi(strData.at(9).toStdString().c_str());
//        if(strData.size()>=11)
//            iter->m_fPrimary = atof(strData.at(10).toStdString().c_str());
//        if(strData.size()>=12)
//            iter->m_fSecondary = atof(strData.at(11).toStdString().c_str());
//        if(strData.size()>=13)
//        {
//            if(strData.at(12).toStdString().c_str()[0] == 'p' || strData.at(12).toStdString().c_str()[0] == 'P')
//                iter->m_nPS = 0;
//            else
//                iter->m_nPS = 1;
//        }
//    }
//    for(int i= 0;i<pComtradeData->m_nChnD;i++)
//    {
//        strData.clear();
//        getline(file,strData);
////        if(strData.size() != 5)
////        {
////            file.close();
////            return errunit(_err_badDnline,"bad dn channelline");
////        }
//        int Dn = 1;
//        if(strData.size()>=1)
//           Dn = atoi(strData.at(0).toStdString().c_str());
////        if(Dn != i+1)
////        {
////            file.close();
////            return errunit(_err_badDnline,"bad Dn channelline ID");
////        }
//        ChnDataD tmp;
//        pComtradeData->ChannelD.push_back(tmp);
//        vector<ChnDataD>::iterator iter = pComtradeData->ChannelD.end() -1;
//        iter->m_nDn = Dn;
//        if(strData.size()>=2)
//            iter->m_strChnName = strData.at(1);
//        if(strData.size()>=3)
//            iter->m_strChnPhase = strData.at(2);
//        if(strData.size()>=4)
//            iter->m_strChnccbm = strData.at(3);
//        if(strData.size()>=5)
//            iter->m_nState = atoi(strData.at(4).toStdString().c_str());
//    }
//    //线路频率
//    strData.clear();
//    getline(file,strData);
//    if(strData.size() != 1)
//    {
//        file.close();
//        return errunit(_err_badLineFreq,"bad LineFreq");
//    }
//    pComtradeData->m_nLineFreq = atof(strData.at(0).toStdString().c_str());
//    //频率数量
//    strData.clear();
//    getline(file,strData);
//    if(strData.size() != 1)
//    {
//        file.close();
//        return errunit(_err_badfrenum,"bad frenum");
//    }
//    pComtradeData->m_nFreqNum = atoi(strData.at(0).toStdString().c_str());
//    if(pComtradeData->m_nFreqNum == 0)pComtradeData->m_nFreqNum = 1;//兼容西门子Comtrade文件
//    pComtradeData->m_nTotalSection = 0;
//    for(int i = 0;i<pComtradeData->m_nFreqNum;i++)
//    {
//        strData.clear();
//        getline(file,strData);
//        if(strData.size() != 2)
//        {
//            file.close();
//            return errunit(_err_badfrenum,"bad frenum Unit");
//        }
//        FreqInfoUnit tmp;
//        tmp.m_nFreq = atoi(strData.at(0).toStdString().c_str());
//        if(tmp.m_nFreq == 0) tmp.m_nFreq = 800;//兼容西门子Comtrade文件
//        tmp.m_nNum = atoi(strData.at(1).toStdString().c_str());
//        tmp.m_nWaveNum = tmp.m_nFreq/pComtradeData->m_nLineFreq;
//        pComtradeData->m_nTotalSection += tmp.m_nNum;
//        tmp.m_nSideNum = pComtradeData->m_nTotalSection;
//        pComtradeData->m_FreqInfo.push_back(tmp);
//    }
//    //根据频率确定断面数量并申请空间
//    pComtradeData->callocBasicData();
//    //时间
//    strData.clear();
//    getline(file,strData,false);
//    if(strData.size() != 1)
//    {
//        file.close();
//        return errunit(_err_badtime,"bad time1");
//    }
//    pComtradeData->time1 = strData.at(0);
//    strData.clear();
//    getline(file,strData,false);
//    if(strData.size() != 1)
//    {
//        file.close();
//        return  errunit(_err_badtime,"bad time2");
//    }
//    pComtradeData->time2 = strData.at(0);
//    //数据文件结构
//    strData.clear();
//    getline(file,strData,false);
//    if(strData.size() != 1)
//    {
//        file.close();
//        return errunit(_err_baddatatype,"bad data type");
//    }
//    pComtradeData->m_strFT = strData.at(0);
//    //系数
////暂不处理
//    file.close();
//    return errunit();

//}

//struct errunit ReadDatANSI(ComtradeData *pComtradeData,const QString &path)
//{
//    QFile file(path);
//    if(!file.open(QIODevice::Truncate|QIODevice::ReadOnly))
//    {
//        return  errunit(_err_nofile,"File error Open *cfg");
//    }
//    QStringList strData;
//    int oneSectionSize = 2 +pComtradeData->m_nChnA + pComtradeData->m_nChnD;
//    for(int section = 0;section<pComtradeData->m_nTotalSection;section++)
//    {
//        strData.clear();
//        getline(file,strData);
//        if(strData.size() != oneSectionSize)
//        {
//            pComtradeData->m_nTotalSection = section;
//            for(vector<FreqInfoUnit>::iterator iter = pComtradeData->m_FreqInfo.begin();iter != pComtradeData->m_FreqInfo.end();++iter)
//            {
//                if(iter->m_nSideNum > pComtradeData->m_nTotalSection)
//                {
//                    iter->m_nNum = pComtradeData->m_nTotalSection- (iter->m_nSideNum - iter->m_nNum);
//                    iter->m_nSideNum = pComtradeData->m_nTotalSection;

//                    if(iter != pComtradeData->m_FreqInfo.end()-1)//存在整段的未录取数据
//                    {
//                        if(iter->m_nNum == 0)
//                        {
//                            pComtradeData->m_FreqInfo.erase(iter,pComtradeData->m_FreqInfo.end());
//                        }
//                        else
//                            pComtradeData->m_FreqInfo.erase(++iter,pComtradeData->m_FreqInfo.end());
//                    }
//                    break;
//                }
//            }
//            pComtradeData->m_nFreqNum = pComtradeData->m_FreqInfo.size();
//            file.close();
//            return errunit();
//        }//if(strData.size() != oneSectionSize)

//        for(int i=0;i<pComtradeData->m_nChnA;i++)
//        {
//            int val = atoi(strData.at(i+2).toStdString().c_str());
//            pComtradeData->ChannelA[i].m_pFData[section] = val * pComtradeData->ChannelA[i].m_fA + pComtradeData->ChannelA[i].m_fB;
//        }
//        int sec1 = section/16;
//        int sec2 = section%16;
//        for(int i = 0;i<pComtradeData->m_nChnD;i++)
//        {
//            int val = atoi(strData.at(i+2+pComtradeData->m_nChnA).toStdString().c_str());
//            if(val == 0)
//                pComtradeData->ChannelD[i].m_pBasicData[sec1] &= (~(0x0001<<sec2));
//            else
//                pComtradeData->ChannelD[i].m_pBasicData[sec1] |= 0x0001<<sec2;
//            if(pComtradeData->ChannelD[i].m_DChangeList.empty())
//            {
//                DChange tmp;
//                tmp.index = 0;
//                tmp.val = val;
//                pComtradeData->ChannelD[i].m_DChangeList.push_back(tmp);
//            }
////            qDebug()<<pComtradeData->ChannelD[i].m_DChangeList.size()<<pComtradeData->ChannelD[i].m_DChangeList.last().val;
//            if(val != pComtradeData->ChannelD[i].m_DChangeList.last().val)//发生变化
//            {
//                pComtradeData->ChannelD[i].m_bChange = true;
//                DChange tmpAdd;
//                tmpAdd.index = section;
//                tmpAdd.val = val;
//                pComtradeData->ChannelD[i].m_DChangeList.push_back(tmpAdd);
//            }
//        }
//    }
//    file.close();
//    return errunit();
//}

//struct errunit ReadDatBinary(ComtradeData *pComtradeData,const QString &path)
//{
//  ////////////////////////////////////
//   QFile file(path);
//   if(!file.open(QIODevice::ReadOnly))
//   {
//       return  errunit(_err_nofile,"File error Open *.dat");
//   }
//   QByteArray byt =  file.readAll();
//   size_t filesize = byt.size();

//   int dn = pComtradeData->m_nChnD/16;
//   if(pComtradeData->m_nChnD%16 != 0)
//       dn++;
//   int secUnitSize = 4 + 4 +pComtradeData->m_nChnA*2 + dn*2;
//   char* pSt = byt.data();
//   char* pD = (char*)calloc(pComtradeData->m_nChnD,sizeof(char));
//   memset(pD,0,sizeof(char)*pComtradeData->m_nChnD);
//   char tmpchar[2];
//   short tmpshort;
//   for(int section = 0;section<pComtradeData->m_nTotalSection;section++)//断面处理
//   {
//       if(secUnitSize*(section+1)>filesize)
//       {
//           pComtradeData->m_nTotalSection = section;
//           for(vector<FreqInfoUnit>::iterator iter = pComtradeData->m_FreqInfo.begin();iter != pComtradeData->m_FreqInfo.end();++iter)
//           {
//               if(iter->m_nSideNum > pComtradeData->m_nTotalSection)
//               {
//                   iter->m_nNum = pComtradeData->m_nTotalSection- (iter->m_nSideNum - iter->m_nNum);
//                   iter->m_nSideNum = pComtradeData->m_nTotalSection;

//                   if(iter != pComtradeData->m_FreqInfo.end()-1)//存在整段的未录取数据
//                   {
//                       if(iter->m_nNum == 0)
//                       {
//                           pComtradeData->m_FreqInfo.erase(iter,pComtradeData->m_FreqInfo.end());
//                       }
//                       else
//                           pComtradeData->m_FreqInfo.erase(++iter,pComtradeData->m_FreqInfo.end());
//                   }
//                   break;
//               }
//           }
//           pComtradeData->m_nFreqNum = pComtradeData->m_FreqInfo.size();
//           if(pD)
//               free(pD);
//           file.close();
//           return errunit();
//       }
//       pSt = byt.data() + secUnitSize*section;

//       for(int i = 0;i<pComtradeData->m_nChnA;i++)//处理模拟通道
//       {
//           tmpchar[0] = pSt[8+i*2];
//           tmpchar[1] = pSt[9+i*2];
//           memcpy(&tmpshort,tmpchar,2);
// //          memcpy(&pComtradeData->ChannelA.at(i).m_pBasicData[section],tmpshort,2);
//           pComtradeData->ChannelA[i].m_pFData[section] = tmpshort *
//                                                          pComtradeData->ChannelA[i].m_fA +
//                                                          pComtradeData->ChannelA[i].m_fB;
//       }
//       int dst = 8+ pComtradeData->m_nChnA*2;
//       //将数字通道从位转换为byte
//       for(int i = 0;i<dn;i++)
//       {
//           for(int j = 0;j<16;j++)
//           {
//               if(i*16+j<pComtradeData->m_nChnD)
//               {
//                   pD[i*16+j] = (char)((pSt[dst + i]>>j) & 0x0001);
//               }
//           }
//       }
//       //将当前截面保存到数字通道中去
//       int sec1 = section/16;
//       int sec2 = section%16;
//       for(int i = 0;i<pComtradeData->m_nChnD;i++)
//       {
//            int val = 0;
//            if(pD[i] == 1)
//                val = 1;

//            if(pD[i] == 1)
//                pComtradeData->ChannelD[i].m_pBasicData[sec1] |= (0x0001<<sec2);
//            else
//                pComtradeData->ChannelD[i].m_pBasicData[sec1] &= (~(0x0001<<sec2));
//            if(pComtradeData->ChannelD[i].m_DChangeList.empty())
//            {
//                DChange tmp;
//                tmp.index = 0;
//                tmp.val = val;
//                pComtradeData->ChannelD[i].m_DChangeList.push_back(tmp);
//            }
//            else
//            {
//                if(val != pComtradeData->ChannelD[i].m_DChangeList.last().val)//发生变化
//                {
//                    pComtradeData->ChannelD[i].m_bChange = true;
//                    DChange tmpAdd;
//                    tmpAdd.index = section;
//                    tmpAdd.val = val;
//                    pComtradeData->ChannelD[i].m_DChangeList.push_back(tmpAdd);
//                }
//            }
//       }
//    }
//    if(pD)
//        free(pD);
//    file.close();
//    return errunit();
//}
//struct errunit ReadDat(ComtradeData *pComtradeData,const QString &datapath)
//{
//    if(0==pComtradeData->m_strFT.compare("BINARY",Qt::CaseInsensitive))
//    {
//        errunit rt = ReadDatBinary(pComtradeData,datapath);
//        return rt;
//    }
//    else
//        return ReadDatANSI(pComtradeData,datapath);
//    return errunit();
//}

//struct errunit ReadComtradeFile(ComtradeData *pComtradeData,QString cfgpath,QString datapath)
//{
//    bool b1 = (pComtradeData == nullptr);
//    bool b2 = (cfgpath == nullptr);
//    bool b3 = (datapath == nullptr);
//    bool b4 = !isFileExists_fopen(cfgpath);
//    bool b5 = !isFileExists_fopen(datapath);
//    if(pComtradeData == nullptr || cfgpath == nullptr || datapath == nullptr ||!isFileExists_fopen(cfgpath) || !isFileExists_fopen(datapath))
//    {
//        return  errunit(_err_nofile,"File error");
//    }
// /*
//验证CRC
//*/
//    pComtradeData->freeData();
//    errunit rt = ReadCFG(pComtradeData,cfgpath);
//    if(rt.rt != 0)
//    {
//        qDebug()<<rt.errstr.c_str();
//        return rt;
//    }
//    else
//    {
//        errunit rt = ReadDat(pComtradeData,datapath.toStdString().c_str());
//        if(rt.rt != 0)
//        {
//            qDebug()<<rt.errstr.c_str();
//            return rt;
//        }
//    }
//    return errunit();
//}


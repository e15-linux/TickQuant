#ifndef __GM_Api_H
#define __GM_Api_H

#include "gm_helper.h"
#include "SMCertApi.h"

struct CMCertSDK_Func
{
    int (*SMCertSDK_Init)(const char *);
    int (*SMCertSDK_Clean)();
    int (*SMCertSDK_New)(const SMCertUserConfig_t *, SMCertSDK_t *);
    int (*SMCertSDK_Free)(SMCertSDK_t );
    int (*SMCertSDK_CertEnroll)(SMCertSDK_t );
    int (*SMCertSDK_CertQuery)(SMCertSDK_t , const SMCert_t **, int *);
    int (*SMCertSDK_ResetPin)(SMCertSDK_t , const char *);
    int (*SMCertSDK_CertRevoke)(SMCertSDK_t , const char *);
    int (*SMCertSDK_CertDelay)(SMCertSDK_t );
    const char *(*SMCertSDK_GetVersion)(void);
};

class  GM_HelperObj : public GM_Helper
{
public:
    GM_HelperObj( CMCertSDK_Func * f);
    virtual ~GM_HelperObj();

    virtual int Init(const char * BrokerID,const char * UserID,const char * pwd,const char * pin,const char * cert_host,long cert_port);

public:
    //7.1.下载证书：
    virtual void CertEnroll();
    //7.2.查询证书：
    virtual const char * CertQuery();
    //7.3.重置PIN：
    virtual void ResetPin(const char * new_pin);
    //7.4.废弃用户证书：
    virtual int CertRevoke(const char * cert_id);
     //7.5.延期本设备用户证书：
    virtual void CertDelay() ;
    //查询并且Revoke
    virtual int CertQueryRevoke() ;

private:
    CMCertSDK_Func * m_func;
    SMCertSDK_t *m_cert ;
    SMCertUserConfig_t *m_cfg ;

    const SMCert_t * cert_list;
    int cert_cnt;

    int m_cert_init ;

};

#endif
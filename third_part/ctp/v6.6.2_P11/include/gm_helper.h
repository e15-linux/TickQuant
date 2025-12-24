#ifndef __GM_Helper_H
#define __GM_Helper_H

#ifdef E15_GM_Helper_export
        #ifndef E15_GM_Helper_API
                #ifdef WIN32
                        #define E15_GM_Helper_API __declspec(dllexport)
                #else
                        #define E15_GM_Helper_API __attribute__((visibility("default")))
                #endif
        #endif
#else
        #ifndef E15_GM_Helper_API
                #ifdef WIN32
                        #define E15_GM_Helper_API __declspec(dllimport)
                #else
                        #define E15_GM_Helper_API
                #endif
        #endif
#endif


typedef enum GM_Provider
{
	GM_Provider_SMI,
	GM_Provider_SMS,
	GM_Provider_SMK,
        GM_Provider_Other,
}GM_Provider;

class E15_GM_Helper_API GM_Helper
{
public:
    GM_Helper(){};
    virtual ~GM_Helper(){};

    virtual int Init(const char * BrokerID,const char * UserID,const char * pwd,const char * pin,const char * cert_host,long cert_port) = 0;

public:
    //7.1.下载证书：
    virtual void CertEnroll() = 0;
    //7.2.查询证书：
    virtual const char * CertQuery() = 0;
    //7.3.重置PIN：
    virtual void ResetPin(const char * new_pin) = 0;
    //7.4.废弃用户证书：
    virtual int CertRevoke(const char * cert_id) = 0;
     //7.5.延期本设备用户证书：
    virtual void CertDelay() = 0;
    //查询并且Revoke
    virtual int CertQueryRevoke() = 0;
};

#ifdef __cplusplus
extern "C"
{
#endif
        E15_GM_Helper_API GM_Helper * GM_Helper_Create(GM_Provider p);
        E15_GM_Helper_API GM_Helper * GM_Helper_Create2( const char * type); //smi/sms/smk

#ifdef __cplusplus
};
#endif

#endif

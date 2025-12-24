#include <string.h>

#include "gm_api.h"

#include "E15_debug.h"
#include "E15_system.h"

const char * l_cert_fn[] = 
{
    "SMCertSDK_Init",
    "SMCertSDK_Clean",
    "SMCertSDK_New",
    "SMCertSDK_Free",
    "SMCertSDK_CertEnroll",
    "SMCertSDK_CertQuery",
    "SMCertSDK_ResetPin",
    "SMCertSDK_CertRevoke",
    "SMCertSDK_CertDelay",
    "SMCertSDK_GetVersion",
};

#ifdef WIN32
const char * l_cert_dll[] = 
{
    "smi_certsdk.dll",
    "sms_certsdk.dll",
    "smk_certsdk.dll",    
};

const char * l_cert_ssl_dll[] = 
{
    "smi_sdk.dll",
    "sms_sdk.dll",
    "smk_sdk.dll",    
};

#else
const char * l_cert_dll[] = 
{
    "smi_certsdk.so",
    "sms_certsdk.so",
    "smk_certsdk.so",    
};

const char * l_cert_ssl_dll[] = 
{
    "smi_sdk.so",
    "sms_sdk.so",
    "smk_sdk.so",    
};

#endif

const char * l_cert_log[] = 
{
    "smi.sdk.log",
    "sms.sdk.log",
    "smk.sdk.log",    
};

static CMCertSDK_Func *cert_sdk_func_obj[3];
static void * cert_sdk_dll[3];
static void * cert_sdk_ssl_dll[3];


__attribute__((constructor)) void gm_api_dll_onstart(void)
{
    for( int i=0; i< 3; i++ )
    {

        cert_sdk_ssl_dll[i] = E15_SystemApi::LoadDll(l_cert_ssl_dll[i]);

        cert_sdk_func_obj[i] = new CMCertSDK_Func;
        cert_sdk_dll[i] = E15_SystemApi::LoadDll(l_cert_dll[i]);
        if( !cert_sdk_dll[i] )
            continue;

        cert_sdk_func_obj[i]->SMCertSDK_Init =  (int (*)(const char *))E15_SystemApi::Function(cert_sdk_dll[i],l_cert_fn[0]); 
        cert_sdk_func_obj[i]->SMCertSDK_Clean = (int (*)()) E15_SystemApi::Function(cert_sdk_dll[i],l_cert_fn[1]);
        cert_sdk_func_obj[i]->SMCertSDK_New = (int (*)(const SMCertUserConfig_t *, SMCertSDK_t *)) E15_SystemApi::Function(cert_sdk_dll[i],l_cert_fn[2]);
        cert_sdk_func_obj[i]->SMCertSDK_Free = (int (*)(SMCertSDK_t )) E15_SystemApi::Function(cert_sdk_dll[i],l_cert_fn[3]);
        cert_sdk_func_obj[i]->SMCertSDK_CertEnroll = (int (*)(SMCertSDK_t )) E15_SystemApi::Function(cert_sdk_dll[i],l_cert_fn[4]);
        cert_sdk_func_obj[i]->SMCertSDK_CertQuery = (int (*)(SMCertSDK_t , const SMCert_t **, int *) ) E15_SystemApi::Function(cert_sdk_dll[i],l_cert_fn[5]);
        cert_sdk_func_obj[i]->SMCertSDK_ResetPin = (int (*)(SMCertSDK_t , const char *)) E15_SystemApi::Function(cert_sdk_dll[i],l_cert_fn[6]);
        cert_sdk_func_obj[i]->SMCertSDK_CertRevoke = (int (*)(SMCertSDK_t , const char *)) E15_SystemApi::Function(cert_sdk_dll[i],l_cert_fn[7]);
        cert_sdk_func_obj[i]->SMCertSDK_CertDelay = (int (*)(SMCertSDK_t )) E15_SystemApi::Function(cert_sdk_dll[i],l_cert_fn[8]);

        cert_sdk_func_obj[i]->SMCertSDK_GetVersion = (const char *(*)())E15_SystemApi::Function(cert_sdk_dll[i], l_cert_fn[9]);

        const char * v = cert_sdk_func_obj[i]->SMCertSDK_GetVersion();
        int r = cert_sdk_func_obj[i]->SMCertSDK_Init(l_cert_log[i]);
        E15_Debug::Printf(0,"%s %s = %d,v = %s\n",l_cert_dll[i],l_cert_fn[0],r,v);
    }
}


__attribute__((destructor)) void gm_api_dll_onstop(void)
{
    for( int i=0; i< 3; i++ )
    {
        delete cert_sdk_func_obj[i];
        E15_SystemApi::UnloadDll(cert_sdk_dll[i]);
        E15_SystemApi::UnloadDll(cert_sdk_ssl_dll[i]);
    }
}


GM_HelperObj::GM_HelperObj(CMCertSDK_Func * f)
{
    m_func = f;
    m_cert = new SMCertSDK_t;
    m_cfg = new SMCertUserConfig_t; 

    memset(m_cfg,0,sizeof(SMCertUserConfig_t));
    m_cert_init = 0 ;
    cert_list = 0;
    cert_cnt = 0;
}

GM_HelperObj::~GM_HelperObj()
{
    if( !m_cert )
        return ;
    ////释放句柄/////
    if( m_cert_init )
        m_func->SMCertSDK_Free(*m_cert);
    m_cert = 0;
}

int GM_HelperObj::Init(const char * BrokerID,const char * UserID,const char * pwd,const char * pin,const char * cert_host,long cert_port) 
{
    int rst = 0;
    if( m_cert_init )
        m_func->SMCertSDK_Free(*m_cert);

    SMCertUserConfig_t * cfg = (SMCertUserConfig_t*)m_cfg;

    cfg->BrokerName = 0;
    cfg->BrokerID = BrokerID;
    cfg->UserID = UserID;
    cfg->Password = pwd;
    cfg->Pin = pin;
    cfg->CertHost = cert_host;

    E15_String port_str;
    port_str.Sprintf("%ld",cert_port);

    cfg->CertPort = cert_port;

    cfg->CertSocket = -1;    
    cfg->TimeoutMs = 5 * 60 * 1000; //5min    

    rst = m_func->SMCertSDK_New(m_cfg , m_cert );

    m_cert_init = 1;
    
    E15_Debug::Printf(0,"SMCertSDK_New ret : 0x%X\n", rst);
    if( rst == SMCERTSDK_ERR_NONE )
        return 1;
    return 0;
}

//7.1.下载证书：
void GM_HelperObj::CertEnroll()
{
    E15_Debug::Printf(0,"SMCertSDK_CertEnroll ...\n");
    int rst = m_func->SMCertSDK_CertEnroll(*m_cert);
    E15_Debug::Printf(0,"SMCertSDK_CertEnroll ret : 0x%X\n", rst);
}

//7.2.查询证书：
const char * GM_HelperObj::CertQuery()
{
    int i;
    if( cert_list )
    {
        for (int i = 0; i < cert_cnt ; i++)
        {
        if( cert_list[i].IsCurrent )
            return cert_list[i].CertID;
        }
        return 0;
    }

    int cert_num = 0;
    const SMCert_t *cert_msg = nullptr;


    int rst = m_func->SMCertSDK_CertQuery(*m_cert, &cert_msg, &cert_num);
    cert_list = cert_msg;
    cert_cnt = cert_num;

    if (rst != SMCERTSDK_ERR_NONE)
    {   
        E15_Debug::Printf(0,"SMCertSDK_CertQuery Error : 0x%X\n", rst);
        return 0;
    }

    if( cert_cnt < 1 )
    {
        E15_Debug::Printf(0,"User has NO Certificate!!!\n");
        return 0;
    }

    for (int i = 0; i < cert_cnt ; i++)
    {
        if( !cert_list[i].IsCurrent )
            continue;
        return cert_list[i].CertID;
    }

    return 0;

}

int GM_HelperObj::CertQueryRevoke() 
{
    CertQuery();

    for (int i = 0; i < cert_cnt; i++)
    {
        SMCert_t t = (SMCert_t)cert_list[i];
        if( !t.IsCurrent  )
            m_func->SMCertSDK_CertRevoke(*(SMCertSDK_t*)m_cert, cert_list[i].CertID);
    }     
    return cert_cnt;
}

//7.3.重置PIN：
//7.3.重置PIN：
void GM_HelperObj::ResetPin(const char * new_pin)
{
    /////商密Api全局初始化/////   
    int rst = m_func->SMCertSDK_ResetPin(*(SMCertSDK_t*)m_cert, new_pin);
}

//7.4.废弃用户证书：
int GM_HelperObj::CertRevoke(const char * cert_id)
{
    /////商密Api全局初始化/////
    int rst ;
    rst = m_func->SMCertSDK_CertRevoke(*(SMCertSDK_t*)m_cert, cert_id);
    E15_Debug::Printf(0,"SMCertSDK_CertRevoke ret = %x!!!\n",rst);
    return rst == 0;
}

//7.5.延期本设备用户证书：
void GM_HelperObj::CertDelay()
{
    /////商密Api全局初始化/////
    /////商密Api创建句柄/////
    
    m_func->SMCertSDK_CertDelay(*(SMCertSDK_t*)m_cert);
}


GM_Helper * GM_Helper_Create(GM_Provider p)
{
    GM_Helper * ret = 0;
    switch( p )
    {
    case GM_Provider_SMI:
        ret = new GM_HelperObj(cert_sdk_func_obj[0]);
        break;
    case GM_Provider_SMS:
        ret = new GM_HelperObj(cert_sdk_func_obj[1]);
        break;
    case GM_Provider_SMK:
        ret = new GM_HelperObj(cert_sdk_func_obj[2]);
        break;
    default:
        break;
    }

    return ret;   
}

GM_Provider gm_name_2_type(const char * type )
{
    if( !type )
        return GM_Provider_Other;
        
    do
    {
        if( *type == 's'  )
            break;
        if( *type == 'S'  )
            break;
        return GM_Provider_Other;
    } while (0);
    
    type++;
    do
    {
        if( *type == 'm'  )
            break;
        if( *type == 'M'  )
            break;
        return GM_Provider_Other;
    } while (0);

    type++;

    switch( *type )
    {
    case 'i':
    case 'I':
        return GM_Provider_SMI;
        break;
    case 's':
    case 'S':
        return GM_Provider_SMS;
        break;
    case 'k':
    case 'K':
        return GM_Provider_SMK;
        break;
    default:
        break;
    }

    return GM_Provider_Other;

}

GM_Helper * GM_Helper_Create2( const char * type)
{
    GM_Provider t = gm_name_2_type(type );
    return GM_Helper_Create( t ) ;
}
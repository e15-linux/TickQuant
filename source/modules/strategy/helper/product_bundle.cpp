#include "product_bundle.h"

ProductBundle::ProductBundle()
{
	info.name = "";
	info.hash = 0;
	vol.buy = 0;
	vol.sell = 0;

	group.plugin_data = &vol;

	group.callback = 0;
	group.info = &info;

	trade_limit.group = 0;
	trade_limit.ins = 0;
	info.product_cnt = 0;
	info.products = 0;
}

ProductBundle::~ProductBundle()
{
	int i;
	for ( i=0; i <info.product_cnt+1; i++)
	{
		delete info.products[i];
	}

	delete [] info.products;

}

ProductBundleRef::ProductBundleRef()
{
	bundle = 0;
	vol = 0;
	index = 0;
}

ProductBundleRef::~ProductBundleRef()
{

}

ProductBundleMember::ProductBundleMember()
{
	bundles = new E15_StrategyBundle*[32];
	for( int i=0; i< 32; i++)
		bundles[i] = 0;
	bundle_cnt = 0;
	dominant = 0;
	minor = 0;
}

ProductBundleMember::~ProductBundleMember()
{
	delete [] bundles;
}


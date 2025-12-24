function getFileName(response)
{
    const disposition = response.headers.get('Content-Disposition')
    if( disposition != null )
    {
        var fileName = disposition.split('filename=')[1].replaceAll('"','');
        fileName = decodeURIComponent(fileName);
        return fileName;
    }
    var info = response.url.split('/');
    var c = info.length;
    if( c > 0 )
        return info[c-1];
    return "未知";
}

async function fetchDownload(url,method='POST')
{
    const response = await window.fetch(url,{
        method,
        body:null,
        headers:{
            "Accept":"application/json",
            "Content-Type":"application/json",
            "X-Requested-With":"XMLHttpRequest"
        }
    });
    const fileName = getFileName(response);
    const blob = await response.blob();

    return {fileName,blob};
}

function downloadFile(url,fileName)
{
    const a = document.createElement('a');
    a.style.display = 'none';
    a.href = url;
    a.download = fileName;
    document.body.appendChild(a);
    a.click();
    document.body.removeChild(a);
}

var filelist = null;
function zip_download()
{
    const zip = new JSZip();
    var finish_cnt = 0;
    var fn_cnt = 0;
    $.each(filelist,function(i,item)
    {
        if ( item[3] != 1)
        {
            fn_cnt++;
        }
    });

    $.each(filelist,function(i,item)
    {
        if ( item[3] != 1)
        {
            fetchDownload(`${dir_url}/${item[0]}`,'GET').then(({fileName,blob}) =>
            {
                zip.file(fileName,blob,{binary:true});
                finish_cnt++;
                if( finish_cnt == fn_cnt )
                {
                    var zip_fn = dir_url.replaceAll('/','.');
                    zip.generateAsync({type:"blob"}).then( function(blob) {
                        const url = window.URL.createObjectURL(blob);
                        downloadFile(url,`${zip_fn}.zip`);
                    });
                }
            });
        }
    });
}

var filelist_columns = [
	{
        field:'fn',
        title:'文件名',
        width:"50%",
        formatter:function (data, row)
        {
            var val = `<a href="${row[0]}">${row[0]}</a>`;
            return val;
        }
    },
	{
        field:'mt',
        title:'修改时间',
        width:"25%",
        formatter:function (data, row)
        {
            return row[1];
        }
    },
	{
        field:'size',
        title:'大小',
        width:"25%",
        formatter:function (data, row)
        {
            return row[2];
        }
    }
    
]

var filelist_view_opt = {
	data:null,
	columns:[filelist_columns]
};

$(document).ready(function()
{
    $(document).attr("title",`Index of ${dir_url}`)
    $('#url_path').text(dir_url);
    $.post(dir_url,function(result){
	    filelist = result.data;

        filelist_view_opt.data = result.data;
        show_grid_view('#filelist',filelist_view_opt).datagrid('enableFilter');
    },"json");
});
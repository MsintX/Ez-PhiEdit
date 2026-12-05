#include "ThirdParty/miniz/miniz.h"
#include <cassert>
#include <cstring>
#include <vector>
int main(){
    const char payload[]="{\"BPMList\":[{\"bpm\":120}],\"judgeLineList\":[]}";
    mz_zip_archive writer{};
    assert(mz_zip_writer_init_heap(&writer,0,0));
    assert(mz_zip_writer_add_mem(&writer,"chart.json",payload,sizeof(payload),MZ_BEST_COMPRESSION));
    void* archive=nullptr;size_t archiveSize=0;
    assert(mz_zip_writer_finalize_heap_archive(&writer,&archive,&archiveSize));
    assert(mz_zip_writer_end(&writer));
    mz_zip_archive reader{};
    assert(mz_zip_reader_init_mem(&reader,archive,archiveSize,0));
    assert(mz_zip_reader_get_num_files(&reader)==1);
    mz_zip_archive_file_stat stat{};
    assert(mz_zip_reader_file_stat(&reader,0,&stat));
    assert(std::strcmp(stat.m_filename,"chart.json")==0);
    std::vector<char> output(static_cast<size_t>(stat.m_uncomp_size)+1,0);
    assert(mz_zip_reader_extract_to_mem(&reader,0,output.data(),static_cast<size_t>(stat.m_uncomp_size),0));
    assert(std::strcmp(output.data(),payload)==0);
    assert(mz_zip_reader_end(&reader));
    mz_free(archive);
    return 0;
}

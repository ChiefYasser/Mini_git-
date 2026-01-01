#include <iostream>
#include <filesystem>
#include <fstream>
#include <string>
#include <zlib.h> // Header for the zlib compression library
#include <vector>
#include <iterator>

#include <openssl/sha.h>

using namespace std;

int main(int argc, char *argv[])
{
    cout << unitbuf;
    cerr << unitbuf;

    cerr << "Logs from your program will appear here!\n";

    if (argc < 2) {
        cerr << "No command provided.\n";
        return EXIT_FAILURE;
    }

    string command = argv[1];

    if (command == "init") {

        try {
            filesystem::create_directory(".git");
            filesystem::create_directory(".git/objects");
            filesystem::create_directory(".git/refs");

            ofstream headFile(".git/HEAD");
            headFile << "ref: refs/heads/main\n";

            cout << "Initialized git directory\n";
        }
        catch (const filesystem::filesystem_error& e) {
            cerr << e.what() << '\n';
            return EXIT_FAILURE;
        }

    }
    else if (command == "cat-file") {
    
        if (argc != 4 || string(argv[2]) != "-p") {
            cerr << "Usage: cat-file -p <hash>\n";
            return EXIT_FAILURE;
        }

        string hash = argv[3];      
        string format = argv[2];   
        string dirName = hash.substr(0, 2);  
        string fileName = hash.substr(2);   

        string path = ".git/objects/" + dirName + "/" + fileName; 

        ifstream file(path, ios::binary);
        if (!file) {
            cerr << "Error: Could not open file " << path << '\n';
            return EXIT_FAILURE;
        }

        vector<char> compressedData((istreambuf_iterator<char>(file)), istreambuf_iterator<char>());
        file.close();

        vector<char> decompressedData(1024 * 1024);

        z_stream strm{};
        strm.next_in = reinterpret_cast<Bytef*>(compressedData.data());
        strm.avail_in = compressedData.size();
        strm.next_out = reinterpret_cast<Bytef*>(decompressedData.data());
        strm.avail_out = decompressedData.size();

        if (inflateInit(&strm) != Z_OK) {
            cerr << "Error: inflateInit failed\n";
            return EXIT_FAILURE;
        }

        int result = inflate(&strm, Z_FINISH);
        if (result != Z_STREAM_END) {
            cerr << "Error: Failed to decompress data\n";
            inflateEnd(&strm);
            return EXIT_FAILURE;
        }

        inflateEnd(&strm);

        char* data = decompressedData.data();
        size_t i = 0;
        while (i < strm.total_out && data[i] != '\0') {
            i++;
        }
        i++;

        cout.write(data + i, strm.total_out - i);

    }
    else if (command == "hash-object") {

        if (argc != 4 || string(argv[2]) != "-w") {
            cerr << "Usage: hash-object -w <file>\n";
            return EXIT_FAILURE;
        }

        string filename = argv[3];

        // read file content in binary mode
        ifstream file(filename, ios::binary);
        if (!file) {
            cerr << "Error: Could not open file\n";
            return EXIT_FAILURE;
        }

        vector<char> content((istreambuf_iterator<char>(file)), istreambuf_iterator<char>());
        file.close();

        // create blob header: blob <size>\0
        string header = "blob " + to_string(content.size()) + '\0';

        vector<unsigned char> fullData;
        fullData.insert(fullData.end(), header.begin(), header.end());
        fullData.insert(fullData.end(), content.begin(), content.end());

        // compute sha1 on uncompressed data
        unsigned char hash[SHA_DIGEST_LENGTH];
        SHA1(fullData.data(), fullData.size(), hash);

        char hexHash[41];
        for (int i = 0; i < 20; i++) {
            sprintf(hexHash + i * 2, "%02x", hash[i]);
        }
        hexHash[40] = '\0';

        string hashStr(hexHash);

        // prepare object path
        string dirName = hashStr.substr(0, 2);
        string fileName = hashStr.substr(2);
        string dirPath = ".git/objects/" + dirName;
        string filePath = dirPath + "/" + fileName;

        filesystem::create_directory(".git");
        filesystem::create_directory(".git/objects");
        filesystem::create_directory(dirPath);

        // compress data before writing
        uLongf compressedSize = compressBound(fullData.size());
        vector<unsigned char> compressedData(compressedSize);

        compress(
            compressedData.data(),
            &compressedSize,
            fullData.data(),
            fullData.size()
        );

        // write compressed object to disk
        ofstream out(filePath, ios::binary);
        out.write(reinterpret_cast<char*>(compressedData.data()), compressedSize);
        out.close();

        // print hash
        cout << hashStr << '\n';
    }
    else {
        cerr << "Unknown command " << command << '\n';
        return EXIT_FAILURE;
    }

    return EXIT_SUCCESS;
}

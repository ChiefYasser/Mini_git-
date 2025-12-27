#include <iostream>
#include <filesystem>
#include <fstream>
#include <string>
#include <zlib.h> // Header for the zlib compression library
#include <vector>
#include <iterator>

using namespace std;

int main(int argc, char *argv[])
{

    // Flush after every std::cout / std::cerr
    cout << unitbuf;
    cerr << unitbuf;
    // You can use print statements as follows for debugging, they'll be visible when running tests.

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
        string dirName = hash.substr(0, 2);  // the first two caracters of the hash has a role pf the id of the directory 
        string fileName = hash.substr(2);   // the res t of the hash 

        string path = ".git/objects/" + dirName + "/" + fileName; 

        // now we going to  open the file but in binary mode so thats why we use ios :: binary 
        ifstream file(path, ios::binary);
        if (!file) {
            cerr << "Error: Could not open file " << path << '\n';
            return EXIT_FAILURE;
        }

        // now we read the compressed data file 
        // so we going to read raw date from the file so we gon use ifstream::read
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
    else {
        cerr << "Unknown command " << command << '\n';
        return EXIT_FAILURE;
    }

    return EXIT_SUCCESS;
}

/*
	Original author of the starter code
    Tanzir Ahmed
    Department of Computer Science & Engineering
    Texas A&M University
    Date: 2/8/20
	
	Please include your Name, UIN, and the date below
	Name:
	UIN:
	Date:
*/
#include "common.h"
#include "FIFORequestChannel.h"
#include <sys/wait.h>
#include <fstream>
#include <filesystem>

using namespace std;

double GetDataPoint(FIFORequestChannel& chan, int p, double t, int e) {
	char buf[MAX_MESSAGE];
	datamsg x(p, t, e);
	memcpy(buf, &x, sizeof(datamsg));
	chan.cwrite(buf, sizeof(datamsg));
	double reply;
	chan.cread(&reply, sizeof(double));

	return reply;
}

void RequestFileMessage(FIFORequestChannel& chan, __int64_t offset, int length, string filename) {
	filemsg fm(offset, length);
	int len = sizeof(filemsg) + (filename.size() + 1);
	char* buf = new char[len];
	memcpy(buf, &fm, sizeof(filemsg));
	strcpy(buf + sizeof(filemsg), filename.c_str());
	chan.cwrite(buf, len);
	delete[] buf;
}

void TransferFile(FIFORequestChannel& chan, string filename) {
	RequestFileMessage(chan, 0, 0, filename);
	__int64_t filelength;
	chan.cread(&filelength, sizeof(__int64_t));

	std::ofstream outFile("received/" + filename, ios::binary);

	__int64_t remaining = filelength;
	__int64_t offset = 0;
	while (remaining > 0) {
		int length = (int) min(remaining, (__int64_t) MAX_MESSAGE);
		RequestFileMessage(chan, offset, length, filename);
		char data[MAX_MESSAGE];
		chan.cread(data, length);

		outFile.write(data, length);
		offset += length;
		remaining -= length;
	}
	outFile.close();
}


int main (int argc, char *argv[]) {

	pid_t pid = fork();

	if (pid == -1) {
		cerr << "Fork failed \n";
		return 1;
	} 
	else if (pid == 0) {
		char* args[] = {(char*)"./server", nullptr};
		execvp(args[0], args);
		cerr << "Exec failed \n";
		return 1;
	} 
	else {
		sleep(1);
	}

	int opt;
	int p = -1;
	double t = -1.0;
	int e = -1;
	string filename = "";
	bool c = false;

	while ((opt = getopt(argc, argv, "p:t:e:f:c")) != -1) {
		switch (opt) {
			case 'p':
				p = atoi (optarg);
				break;
			case 't':
				t = atof (optarg);
				break;
			case 'e':
				e = atoi (optarg);
				break;
			case 'f':
				filename = optarg;
				break;
			case 'c':
				c = true;
				break;
		}
	}

    FIFORequestChannel chan("control", FIFORequestChannel::CLIENT_SIDE);

	// individual data point request
	if (p != -1 && t != -1.0 && e != -1 && filename == "" && !c) {
		double reply = GetDataPoint(chan, p, t, e);
		cout << "For person " << p << ", at time " << t << ", the value of ecg " << e << " is " << reply << endl;
	}
	// 1000 data point request
	else if (p != -1 && t == -1.0 && e == -1 && filename == "" && !c) {
		std::ofstream outFile("received/x1.csv");
		if (!outFile) {
			std::cerr << "Error opening file \n";
			return 1;
		}

		for (t = 0.0; t < 4.0; t+= 0.004) {
			double ecg1 = GetDataPoint(chan, p, t, 1);
			double ecg2 = GetDataPoint(chan, p, t, 2);

			outFile << t << "," << ecg1 << "," << ecg2 << endl;
		}
		outFile.close();
	}
	// file request
	else if (p == -1 && t == -1.0 && e == -1 && filename != "" && !c) {
		TransferFile(chan, filename);
	}
	// new channel file request
	else if (p == -1 && t == -1.0 && e == -1 && filename != "" && c) {
		MESSAGE_TYPE n = NEWCHANNEL_MSG;
		chan.cwrite(&n, sizeof(MESSAGE_TYPE));
		char buf[MAX_MESSAGE];
		chan.cread(buf, MAX_MESSAGE);
		string channelname(buf);

		FIFORequestChannel newchan(channelname, FIFORequestChannel::CLIENT_SIDE);
		TransferFile(newchan, filename);

		MESSAGE_TYPE q = QUIT_MSG;
    	newchan.cwrite(&q, sizeof(MESSAGE_TYPE));
	}

	// closing the channel    
    MESSAGE_TYPE m = QUIT_MSG;
    chan.cwrite(&m, sizeof(MESSAGE_TYPE));
}

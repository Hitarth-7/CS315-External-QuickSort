#include <bits/stdc++.h>
#include <fstream>
using namespace std;
int totSeeks, totTransfers, totPartitionPasses, totalKeys, keySize, blockSize, totMemBlocks, keysPerBlock, totalBlocks;
ostream *partitionsFileOut = &cout;
ostream *sortedFileOut = &cout;
ostream *costFileOut = &cout;

void externalQuickSort(vector<vector<int>> &inputDataDisk, vector<int> &totMemory)
{
    totPartitionPasses++;
    int currPartitionRank = totPartitionPasses;
    int phaseSeeks = 0, phaseTransfers = 0;
    int currDiskSize = inputDataDisk.size();
    if (currDiskSize <= totMemBlocks)
    {
        (*partitionsFileOut) << "*******************************************************************" << '\n';
        (*partitionsFileOut) << "*" << "                        BASE CASE                                " << "*" << '\n';
        (*partitionsFileOut) << "*******************************************************************" << '\n';
        (*partitionsFileOut) << "\n\n";
        if (currDiskSize == 0)
        {
            (*partitionsFileOut) << "The disk is empty and hence there is nothing to display" << '\n';
            (*partitionsFileOut) << "\n\n";
        }
        else
        {
            (*partitionsFileOut) << "Assuming the base case to be a single partition pass,\nit sorts in-memory so no further partitioning" << '\n';
            (*partitionsFileOut) << "\n\n";
        }

        if (costFileOut != &cout)
        {
            (*costFileOut) << "*******************************************************************" << '\n';
            (*costFileOut) << "*" << "                        BASE CASE                                " << "*" << '\n';
            (*costFileOut) << "*******************************************************************" << '\n';
            (*costFileOut) << "\n\n";
        }
        if (sortedFileOut != &cout)
        {
            (*sortedFileOut) << "*******************************************************************" << '\n';
            (*sortedFileOut) << "*" << "                        BASE CASE                                " << "*" << '\n';
            (*sortedFileOut) << "*******************************************************************" << '\n';
            (*sortedFileOut) << "\n\n";
        }

        int readSubPhaseSeeks = 0, readSubPhaseTransfers = 0, writeSubPhaseSeeks = 0, writeSubPhaseTransfers = 0;
        int memIndex = 0;
        // Read into memory
        if (currDiskSize != 0)
            readSubPhaseSeeks++;
        for (int blockInd = 0; blockInd < currDiskSize; blockInd++)
        {
            vector<int> currReadBlock = inputDataDisk[blockInd];
            int currReadKeysPerBlock = currReadBlock.size();
            readSubPhaseTransfers++;
            for (int readKeyIndex = 0; readKeyIndex < currReadKeysPerBlock; readKeyIndex++)
            {
                totMemory[memIndex++] = currReadBlock[readKeyIndex];
            }
        }
        if (currDiskSize == 0)
        {
            (*costFileOut) << "The disk is empty and hence 0 blocks to seek or transfer" << '\n';
            (*costFileOut) << "\n\n";
        }
        (*costFileOut) << "---------------------READ SUB-PHASE--------------------------------" << '\n';
        (*costFileOut) << "Total Read Sub-phase seeks for Partition #" << currPartitionRank << " = " << readSubPhaseSeeks << '\n';
        (*costFileOut) << "Total Read Sub-phase transfers for Partition #" << currPartitionRank << " = " << readSubPhaseTransfers << '\n';
        (*costFileOut) << '\n';
        // Sort within memory
        sort(totMemory.begin(), totMemory.begin() + memIndex);

        // Write-back in place for inputDataDisk
        vector<int> currWriteBlock;
        // currWriteBlock.reserve(totalKeys);
        if (currDiskSize != 0)
            writeSubPhaseSeeks++;
        int blockInd = 0;
        for (int writeKeyIndex = 0; writeKeyIndex < memIndex; writeKeyIndex++)
        {
            currWriteBlock.push_back(totMemory[writeKeyIndex]);
            if (currWriteBlock.size() == keysPerBlock)
            {
                inputDataDisk[blockInd++] = currWriteBlock;
                writeSubPhaseTransfers++;
                currWriteBlock.clear();
            }
        }
        // flush the last block
        if (!currWriteBlock.empty())
        {
            inputDataDisk[blockInd++] = currWriteBlock;
            writeSubPhaseTransfers++;
            currWriteBlock.clear();
        }

        (*sortedFileOut) << "------------------SORTED OUTPUT FOR PARTITION #" << currPartitionRank << "----------------" << '\n';
        (*sortedFileOut) << "\n";
        if (currDiskSize == 0)
        {
            (*sortedFileOut) << "The disk is empty and hence there is nothing to display" << '\n';
            (*sortedFileOut) << "\n\n";
        }
        int currDiskPrintSize = inputDataDisk.size();
        for (int blockPrintInd = 0; blockPrintInd < currDiskPrintSize; blockPrintInd++)
        {
            int currBlockPrintSize = inputDataDisk[blockPrintInd].size();
            (*sortedFileOut) << "Block #" << blockInd + 1 << " :-    ";
            for (int keyPrintInd = 0; keyPrintInd < currBlockPrintSize; keyPrintInd++)
            {
                (*sortedFileOut) << inputDataDisk[blockPrintInd][keyPrintInd] << " ";
            }
            (*sortedFileOut) << '\n';
        }
        (*sortedFileOut) << "\n\n\n";

        (*costFileOut) << "---------------------WRITE SUB-PHASE-------------------------------" << '\n';
        (*costFileOut) << "Total Write Sub-phase seeks for Partition #" << currPartitionRank << " = " << writeSubPhaseSeeks << '\n';
        (*costFileOut) << "Total Write Sub-phase transfers for Partition #" << currPartitionRank << " = " << writeSubPhaseTransfers << '\n';
        (*costFileOut) << "\n";
        phaseSeeks = readSubPhaseSeeks + writeSubPhaseSeeks;
        phaseTransfers = readSubPhaseTransfers + writeSubPhaseTransfers;
        (*costFileOut) << "--------------------OVERALL PHASE----------------------------------" << '\n';
        (*costFileOut) << "Total phase seeks for Partition #" << currPartitionRank << " = " << phaseSeeks << '\n';
        (*costFileOut) << "Total phase transfers for Partition #" << currPartitionRank << " = " << phaseTransfers << '\n';
        (*costFileOut) << "\n\n\n";
        totSeeks += phaseSeeks;
        totTransfers += phaseTransfers;
        return;
    }
    vector<vector<int>> leftPartitionDisk, rightPartitionDisk, equalPartitionDisk;
    int partitionReadSubPhaseSeeks = 0, partitionWriteSubPhaseSeeks = 0, mergeWriteSubPhaseSeeks = 0, mergeReadSubPhaseSeeks = 0, partitionReadSubPhaseTransfers = 0, partitionWriteSubPhaseTransfers = 0, mergeReadSubPhaseTransfers = 0, mergeWriteSubPhaseTransfers = 0;
    bool pivotFlag = false;
    int currPivot;
    int leftPartitionIndex = 0, rightPartitionIndex = keysPerBlock, equalPartitionIndex = 2 * keysPerBlock;
    for (int blockInd = 0; blockInd < currDiskSize; blockInd += totMemBlocks - 3)
    {
        partitionReadSubPhaseSeeks++;
        // Read Subphase
        int memIndex = 3 * keysPerBlock;
        for (int blockOffset = 0; (blockOffset < totMemBlocks - 3) && ((blockInd + blockOffset) < currDiskSize); blockOffset++)
        {
            partitionReadSubPhaseTransfers++;
            vector<int> currReadBlock = inputDataDisk[blockInd + blockOffset];
            int currReadKeysPerBlock = currReadBlock.size();
            for (int readKeyIndex = 0; readKeyIndex < currReadKeysPerBlock; readKeyIndex++)
            {
                totMemory[memIndex++] = currReadBlock[readKeyIndex];
            }
        }
        // Cache pivot
        if (!pivotFlag)
        {
            totMemory[2 * keysPerBlock] = totMemory[3 * keysPerBlock];
            currPivot = totMemory[2 * keysPerBlock];
            pivotFlag = true;
        }
        // Partition phase

        vector<int> currWriteBlock;
        // currWriteBlock.reserve(keysPerBlock);
        for (int memPartitionIndex = 3 * keysPerBlock; memPartitionIndex < memIndex; memPartitionIndex++)
        {
            if (totMemory[memPartitionIndex] < currPivot)
            {
                totMemory[leftPartitionIndex++] = totMemory[memPartitionIndex];
                if (leftPartitionIndex == keysPerBlock)
                {
                    for (int writeKeyIndex = 0; writeKeyIndex < keysPerBlock; writeKeyIndex++)
                    {
                        currWriteBlock.push_back(totMemory[writeKeyIndex]);
                    }
                    leftPartitionDisk.push_back(currWriteBlock);
                    partitionWriteSubPhaseSeeks++;
                    partitionWriteSubPhaseTransfers++;
                    leftPartitionIndex = 0;
                    currWriteBlock.clear();
                }
            }
            else if (totMemory[memPartitionIndex] == currPivot)
            {
                totMemory[equalPartitionIndex++] = totMemory[memPartitionIndex];
                if (equalPartitionIndex == 3 * keysPerBlock)
                {
                    for (int writeKeyIndex = 2 * keysPerBlock; writeKeyIndex < 3 * keysPerBlock; writeKeyIndex++)
                    {
                        currWriteBlock.push_back(totMemory[writeKeyIndex]);
                    }
                    equalPartitionDisk.push_back(currWriteBlock);
                    partitionWriteSubPhaseSeeks++;
                    partitionWriteSubPhaseTransfers++;
                    equalPartitionIndex = 2 * keysPerBlock;
                    currWriteBlock.clear();
                }
            }
            else
            {
                totMemory[rightPartitionIndex++] = totMemory[memPartitionIndex];
                if (rightPartitionIndex == 2 * keysPerBlock)
                {
                    for (int writeKeyIndex = keysPerBlock; writeKeyIndex < 2 * keysPerBlock; writeKeyIndex++)
                    {
                        currWriteBlock.push_back(totMemory[writeKeyIndex]);
                    }
                    rightPartitionDisk.push_back(currWriteBlock);
                    partitionWriteSubPhaseSeeks++;
                    partitionWriteSubPhaseTransfers++;
                    rightPartitionIndex = keysPerBlock;
                    currWriteBlock.clear();
                }
            }
        }
    }
    // flush the left and right output buffers in the memory for the last block
    vector<int> currWriteBlock;
    // currWriteBlock.reserve(keysPerBlock);
    if (leftPartitionIndex != 0)
    {
        for (int writeKeyIndex = 0; writeKeyIndex < leftPartitionIndex; writeKeyIndex++)
        {
            currWriteBlock.push_back(totMemory[writeKeyIndex]);
        }
        leftPartitionDisk.push_back(currWriteBlock);
        partitionWriteSubPhaseSeeks++;
        partitionWriteSubPhaseTransfers++;
        leftPartitionIndex = 0;
        currWriteBlock.clear();
    }
    if (rightPartitionIndex != keysPerBlock)
    {
        for (int writeKeyIndex = keysPerBlock; writeKeyIndex < rightPartitionIndex; writeKeyIndex++)
        {
            currWriteBlock.push_back(totMemory[writeKeyIndex]);
        }
        rightPartitionDisk.push_back(currWriteBlock);
        partitionWriteSubPhaseSeeks++;
        partitionWriteSubPhaseTransfers++;
        rightPartitionIndex = keysPerBlock;
        currWriteBlock.clear();
    }
    if (equalPartitionIndex != 2 * keysPerBlock)
    {
        for (int writeKeyIndex = 2 * keysPerBlock; writeKeyIndex < equalPartitionIndex; writeKeyIndex++)
        {
            currWriteBlock.push_back(totMemory[writeKeyIndex]);
        }
        equalPartitionDisk.push_back(currWriteBlock);
        partitionWriteSubPhaseSeeks++;
        partitionWriteSubPhaseTransfers++;
        equalPartitionIndex = 2 * keysPerBlock;
        currWriteBlock.clear();
    }
    int leftDiskPrintSize = leftPartitionDisk.size();
    int equalDiskPrintSize = equalPartitionDisk.size();
    int rightDiskPrintSize = rightPartitionDisk.size();
    (*partitionsFileOut) << "*******************************************************************" << '\n';
    (*partitionsFileOut) << "*" << "           LEFT AND RIGHT PARTITIONS FOR PARTITION PASS #" << currPartitionRank << "       " << "*" << '\n';
    (*partitionsFileOut) << "*******************************************************************" << '\n';
    (*partitionsFileOut) << "\n\n";

    (*partitionsFileOut) << "-----------------------LEFT PARTITION------------------------------" << '\n';
    for (int blockPrintInd = 0; blockPrintInd < leftDiskPrintSize; blockPrintInd++)
    {
        int currBlockPrintSize = leftPartitionDisk[blockPrintInd].size();
        (*partitionsFileOut) << "Block #" << blockPrintInd + 1 << " :-    ";
        for (int keyPrintInd = 0; keyPrintInd < currBlockPrintSize; keyPrintInd++)
        {
            (*partitionsFileOut) << leftPartitionDisk[blockPrintInd][keyPrintInd] << " ";
        }
        (*partitionsFileOut) << '\n';
    }
    (*partitionsFileOut) << '\n';

    (*partitionsFileOut) << "-----------------------PIVOT PARTITION-----------------------------" << '\n';
    for (int blockPrintInd = 0; blockPrintInd < equalDiskPrintSize; blockPrintInd++)
    {
        int currBlockPrintSize = equalPartitionDisk[blockPrintInd].size();
        (*partitionsFileOut) << "Block #" << blockPrintInd + 1 << " :-    ";
        for (int keyPrintInd = 0; keyPrintInd < currBlockPrintSize; keyPrintInd++)
        {
            (*partitionsFileOut) << equalPartitionDisk[blockPrintInd][keyPrintInd] << " ";
        }
        (*partitionsFileOut) << '\n';
    }
    (*partitionsFileOut) << '\n';

    (*partitionsFileOut) << "-----------------------RIGHT PARTITION-----------------------------" << '\n';
    for (int blockPrintInd = 0; blockPrintInd < rightDiskPrintSize; blockPrintInd++)
    {
        int currBlockPrintSize = rightPartitionDisk[blockPrintInd].size();
        (*partitionsFileOut) << "Block #" << blockPrintInd + 1 << " :-    ";
        for (int keyPrintInd = 0; keyPrintInd < currBlockPrintSize; keyPrintInd++)
        {
            (*partitionsFileOut) << rightPartitionDisk[blockPrintInd][keyPrintInd] << " ";
        }
        (*partitionsFileOut) << '\n';
    }
    (*partitionsFileOut) << '\n';

    // Recursively sort the left and right partitions
    externalQuickSort(leftPartitionDisk, totMemory);
    externalQuickSort(rightPartitionDisk, totMemory);

    // Merge the sorted left and right partitions by sequentially bringing them into memory
    int leftPartitionDiskSize = leftPartitionDisk.size();
    int writeBlockIndex = 0;
    // inputDataDisk.clear();
    for (int readBlockInd = 0; readBlockInd < leftPartitionDiskSize; readBlockInd += totMemBlocks)
    {
        mergeReadSubPhaseSeeks++;
        // Read batches of blocks from left partition
        int memIndex = 0;
        for (int readBlockOffset = 0; (readBlockOffset < totMemBlocks) && ((readBlockInd + readBlockOffset) < leftPartitionDiskSize); readBlockOffset++)
        {
            mergeReadSubPhaseTransfers++;
            vector<int> currReadBlock = leftPartitionDisk[readBlockInd + readBlockOffset];
            int currKeysPerBlock = currReadBlock.size();
            for (int readKeyIndex = 0; readKeyIndex < currKeysPerBlock; readKeyIndex++)
            {
                totMemory[memIndex++] = currReadBlock[readKeyIndex];
            }
        }
        // flush the memory to inputDataDisk

        mergeWriteSubPhaseSeeks++;
        for (int memKeyIndex = 0; memKeyIndex < memIndex; memKeyIndex++)
        {
            currWriteBlock.push_back(totMemory[memKeyIndex]);
            if (currWriteBlock.size() == keysPerBlock)
            {
                inputDataDisk[writeBlockIndex++] = currWriteBlock;

                mergeWriteSubPhaseTransfers++;
                // inputDataDisk.push_back(currWriteBlock);
                currWriteBlock.clear();
            }
        }
    }

    int equalPartitionDiskSize = equalPartitionDisk.size();
    for (int readBlockInd = 0; readBlockInd < equalPartitionDiskSize; readBlockInd += totMemBlocks)
    {
        mergeReadSubPhaseSeeks++;
        // Read batches of blocks from left partition
        int memIndex = 0;
        for (int readBlockOffset = 0; (readBlockOffset < totMemBlocks) && ((readBlockInd + readBlockOffset) < equalPartitionDiskSize); readBlockOffset++)
        {
            mergeReadSubPhaseTransfers++;
            vector<int> currReadBlock = equalPartitionDisk[readBlockInd + readBlockOffset];
            int currKeysPerBlock = currReadBlock.size();
            for (int readKeyIndex = 0; readKeyIndex < currKeysPerBlock; readKeyIndex++)
            {
                totMemory[memIndex++] = currReadBlock[readKeyIndex];
            }
        }
        // flush the memory to inputDataDisk

        mergeWriteSubPhaseSeeks++;
        for (int memKeyIndex = 0; memKeyIndex < memIndex; memKeyIndex++)
        {
            currWriteBlock.push_back(totMemory[memKeyIndex]);
            if (currWriteBlock.size() == keysPerBlock)
            {
                inputDataDisk[writeBlockIndex++] = currWriteBlock;
                mergeWriteSubPhaseTransfers++;
                // inputDataDisk.push_back(currWriteBlock);
                currWriteBlock.clear();
            }
        }
    }

    int rightPartitionDiskSize = rightPartitionDisk.size();
    for (int readBlockInd = 0; readBlockInd < rightPartitionDiskSize; readBlockInd += totMemBlocks)
    {
        mergeReadSubPhaseSeeks++;
        // Read batches of blocks from left partition
        int memIndex = 0;
        for (int readBlockOffset = 0; (readBlockOffset < totMemBlocks) && ((readBlockInd + readBlockOffset) < rightPartitionDiskSize); readBlockOffset++)
        {
            mergeReadSubPhaseTransfers++;
            vector<int> currReadBlock = rightPartitionDisk[readBlockInd + readBlockOffset];
            int currKeysPerBlock = currReadBlock.size();
            for (int readKeyIndex = 0; readKeyIndex < currKeysPerBlock; readKeyIndex++)
            {
                totMemory[memIndex++] = currReadBlock[readKeyIndex];
            }
        }
        // flush the memory to inputDataDisk

        mergeWriteSubPhaseSeeks++;
        for (int memKeyIndex = 0; memKeyIndex < memIndex; memKeyIndex++)
        {
            currWriteBlock.push_back(totMemory[memKeyIndex]);
            if (currWriteBlock.size() == keysPerBlock)
            {
                inputDataDisk[writeBlockIndex++] = currWriteBlock;
                mergeWriteSubPhaseTransfers++;
                // inputDataDisk.push_back(currWriteBlock);
                currWriteBlock.clear();
            }
        }
    }
    if (!currWriteBlock.empty())
    {
        inputDataDisk[writeBlockIndex++] = currWriteBlock;
        mergeWriteSubPhaseTransfers++;
        // inputDataDisk.push_back(currWriteBlock);
        currWriteBlock.clear();
    }

    (*sortedFileOut) << "*******************************************************************" << '\n';
    (*sortedFileOut) << "*" << "                SORTED OUTPUT FOR PARTITION PASS #" << currPartitionRank << "             " << "*" << '\n';
    (*sortedFileOut) << "*******************************************************************" << '\n';
    (*sortedFileOut) << "\n\n";
    int currDiskPrintSize = inputDataDisk.size();
    for (int blockPrintInd = 0; blockPrintInd < currDiskPrintSize; blockPrintInd++)
    {
        int currBlockPrintSize = inputDataDisk[blockPrintInd].size();
        (*sortedFileOut) << "Block #" << blockPrintInd + 1 << " :-    ";
        for (int keyPrintInd = 0; keyPrintInd < currBlockPrintSize; keyPrintInd++)
        {
            (*sortedFileOut) << inputDataDisk[blockPrintInd][keyPrintInd] << " ";
        }
        (*sortedFileOut) << '\n';
    }
    (*sortedFileOut) << "\n\n\n";

    (*costFileOut) << "*******************************************************************" << '\n';
    (*costFileOut) << "*" << "                     COSTS FOR PARTITION PASS #" << currPartitionRank << "                " << "*" << '\n';
    (*costFileOut) << "*******************************************************************" << '\n';
    (*costFileOut) << "\n\n";

    (*costFileOut) << "------------------PARTITION-READ SUB-PHASE-------------------------" << '\n';
    (*costFileOut) << "Total Partition-Read Sub-phase seeks for Partition #" << currPartitionRank << " = " << partitionReadSubPhaseSeeks << '\n';
    (*costFileOut) << "Total Partition-Read Sub-phase transfers for Partition #" << currPartitionRank << " = " << partitionReadSubPhaseTransfers << '\n';
    (*costFileOut) << '\n';

    (*costFileOut) << "-----------------PARTITION-WRITE SUB-PHASE-------------------------" << '\n';
    (*costFileOut) << "Total Partition-Write Sub-phase seeks for Partition #" << currPartitionRank << " = " << partitionWriteSubPhaseSeeks << '\n';
    (*costFileOut) << "Total Partition-Write Sub-phase transfers for Partition #" << currPartitionRank << " = " << partitionWriteSubPhaseTransfers << '\n';
    (*costFileOut) << '\n';

    (*costFileOut) << "----------------------MERGE-READ SUB-PHASE-------------------------" << '\n';
    (*costFileOut) << "Total Merge-Read Sub-phase seeks for Partition #" << currPartitionRank << " = " << mergeReadSubPhaseSeeks << '\n';
    (*costFileOut) << "Total Merge-Read Sub-phase transfers for Partition #" << currPartitionRank << " = " << mergeReadSubPhaseTransfers << '\n';
    (*costFileOut) << '\n';

    (*costFileOut) << "---------------------MERGE-WRITE SUB-PHASE-------------------------" << '\n';
    (*costFileOut) << "Total Merge-Write Sub-phase seeks for Partition #" << currPartitionRank << " = " << mergeWriteSubPhaseSeeks << '\n';
    (*costFileOut) << "Total Merge-Write Sub-phase transfers for Partition #" << currPartitionRank << " = " << mergeWriteSubPhaseTransfers << '\n';
    (*costFileOut) << '\n';

    phaseSeeks = partitionReadSubPhaseSeeks + partitionWriteSubPhaseSeeks + mergeReadSubPhaseSeeks + mergeWriteSubPhaseSeeks;
    phaseTransfers = partitionReadSubPhaseTransfers + partitionWriteSubPhaseTransfers + mergeReadSubPhaseTransfers + mergeWriteSubPhaseTransfers;
    totSeeks += phaseSeeks;
    totTransfers += phaseTransfers;

    (*costFileOut) << "-------------------TOTAL COST OF THE PHASE-------------------------" << '\n';
    (*costFileOut) << "Total Phase Seeks for Partition #" << currPartitionRank << " = " << phaseSeeks << '\n';
    (*costFileOut) << "Total Phase Transfers for Partition #" << currPartitionRank << " = " << phaseTransfers << '\n';
    (*costFileOut) << "\n\n\n";

    return;
}

int main(int argc, char *argv[])
{
    if (argc != 6)
    {
        cout << "Usage : ./program-name input-file n k b m\n";
        return 1;
    }
    string inputFileName = argv[1];
    totalKeys = stoi(argv[2]);
    keySize = stoi(argv[3]);
    blockSize = stoi(argv[4]);
    totMemBlocks = stoi(argv[5]);
    keysPerBlock = floor(blockSize / keySize);
    totalBlocks = ceil((keySize * totalKeys) / blockSize);
    totPartitionPasses = 0;
    totSeeks = 0;
    totTransfers = 0;
    if (totalKeys <= 0 || keySize <= 0 || blockSize <= 0 || totMemBlocks <= 0)
    {
        cout << "Error : All numeric values must be positive\n";
        return 1;
    }
    if (blockSize < keySize)
    {
        cout << "Error : Block size must be greater than or equal key size to store atleast one key in it\n";
        return 1;
    }
    if (totMemBlocks <= 3)
    {
        cout << "Error : Memory must be atleast 4 blocks for partitioning. 1 read buffer block + 3 output buffer blocks\n";
        return 1;
    }
    ifstream inputFile(inputFileName);
    ofstream partitionFile("partitionFile.txt");
    ofstream costFile("costFile.txt");
    ofstream sortedFile("sortedFile.txt");
    if (partitionFile.is_open())
    {
        partitionsFileOut = &partitionFile;
    }
    if (costFile.is_open())
    {
        costFileOut = &costFile;
    }
    if (sortedFile.is_open())
    {
        sortedFileOut = &sortedFile;
    }
    if (!inputFile)
    {
        cout << "Error in opening the input file" << '\n';
        return 1;
    }

    vector<vector<int>> inputDiskData;
    inputDiskData.reserve(totalBlocks);

    string currLine;

    vector<int> currBlock;
    currBlock.reserve(keysPerBlock);

    int totKeysInFile = 0;
    while (getline(inputFile, currLine))
    {
        int currKey = stoi(currLine);
        totKeysInFile++;
        currBlock.push_back(currKey);
        if (currBlock.size() == keysPerBlock)
        {
            inputDiskData.push_back(currBlock);
            currBlock.clear();
        }
    }
    if (!currBlock.empty())
    {
        inputDiskData.push_back(currBlock);
    }
    if (totKeysInFile != totalKeys)
    {
        cout << "Error : Number of keys in the input file are not equal to total keys provided in the input argument\n";
        return 1;
    }
    vector<int> totMemory(totMemBlocks * keysPerBlock);
    // cout << "clear till now" << '\n';
    externalQuickSort(inputDiskData, totMemory);
    // cout << "clear till now as well" << '\n';
    partitionFile.close();
    costFile.close();
    sortedFile.close();
    ifstream partitionFilein("partitionFile.txt");
    string partitionFileLine;
    while (getline(partitionFilein, partitionFileLine))
    {
        cout << partitionFileLine << '\n';
    }
    partitionFilein.close();

    ifstream costFilein("costFile.txt");
    string costFileLine;
    while (getline(costFilein, costFileLine))
    {
        cout << costFileLine << '\n';
    }
    costFilein.close();

    ifstream sortedFilein("sortedFile.txt");
    string sortedFileLine;
    while (getline(sortedFilein, sortedFileLine))
    {
        cout << sortedFileLine << '\n';
    }
    sortedFilein.close();

    cout << "*******************************************************************" << '\n';
    cout << "*" << "                       FINAL SORTED OUTPUT                       " << "*" << '\n';
    cout << "*******************************************************************" << '\n';
    cout << "\n";
    for (int i = 0; i < inputDiskData.size(); i++)
    {
        for (int j = 0; j < inputDiskData[i].size(); j++)
        {
            cout << inputDiskData[i][j] << " ";
        }
        cout << '\n';
    }
    cout << "\n\n\n";
    cout << "*******************************************************************" << '\n';
    cout << "*" << "                       TOTAL PARTITION PASSES                    " << "*" << '\n';
    cout << "*******************************************************************" << '\n';
    cout << "Total partition passes = " << totPartitionPasses << '\n';
    cout << "\n\n";

    cout << "*******************************************************************" << '\n';
    cout << "*" << "                TOTAL DISK SEEKS AND TRANSFERS                   " << "*" << '\n';
    cout << "*******************************************************************" << '\n';
    cout << "Total final seeks = " << totSeeks << '\n';
    cout << "Total final transfers = " << totTransfers << '\n';
    cout << "\n\n";
    return 0;
}
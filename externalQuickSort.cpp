#include <bits/stdc++.h>
#include <fstream>
using namespace std;

// Input and output variables
int totSeeks, totTransfers, totPartitionPasses, totalKeys, keySize, blockSize, totMemBlocks, keysPerBlock, totalBlocks;

// Output stream objects initialization
// Creating three files for storing the partitions after each quicksort call, sorted output after each call, cost in terms of disk seeks and transfers, respectively
ostream *partitionsFileOut = &cout;
ostream *sortedFileOut = &cout;
ostream *costFileOut = &cout;

// Disk-aware quicksort function takes in input the address of disk where data is present and the address of fixed memory/RAM
void externalQuickSort(vector<vector<int>> &inputDataDisk, vector<int> &totMemory)
{
    // Always increment the partition passess, each time the function is called
    // Assume the sorting happening in the base case will not do any further partitions but sort in-place
    // Hence treating the base case as a single standalone partition pass
    totPartitionPasses++;

    // Storing the current number of partition passess in a local variable since the global counter will change after the recursion calls
    // 1-based indexing hence the current number of partition passess also serve as the rank of current partition pass
    int currPartitionRank = totPartitionPasses;

    // Initializing total phase disk cost variables
    int phaseSeeks = 0, phaseTransfers = 0;

    // Representative of the disk size
    int currDiskSize = inputDataDisk.size();

    // Checking the base case, where the disk size(in blocks) is less than or equal to the total memory size(in blocks)
    // If so, bring the entire disk data into memory and then sort it using any optimal sorting algorithm
    // After sorting in memory, overwrite the output back to the original disk
    if (currDiskSize <= totMemBlocks)
    {
        // Printing/redirecting the heading to the files
        (*partitionsFileOut) << "*******************************************************************" << '\n';
        (*partitionsFileOut) << "*" << "                        BASE CASE                                " << "*" << '\n';
        (*partitionsFileOut) << "*******************************************************************" << '\n';
        (*partitionsFileOut) << "\n\n";

        // Check for empty disk
        if (currDiskSize == 0)
        {
            (*partitionsFileOut) << "---------------------------PARTITION PASS #" << currPartitionRank << "--------------------" << '\n';
            (*partitionsFileOut) << "The disk is empty and hence there is nothing to display" << '\n';
            (*partitionsFileOut) << "\n\n";
        }
        else
        {
            (*partitionsFileOut) << "---------------------------PARTITION PASS #" << currPartitionRank << "--------------------" << '\n';
            (*partitionsFileOut) << "Assuming the base case to be a single partition pass,\nit sorts in-memory so no further partitioning" << '\n';
            (*partitionsFileOut) << "\n\n";
        }

        // the output streams will be file pointers or std out depending on existence of valid file.
        // Hence, check to make sure duplicate output is not printed on the terminal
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

        // Initializing sub-phase disk cost variables
        int readSubPhaseSeeks = 0, readSubPhaseTransfers = 0, writeSubPhaseSeeks = 0, writeSubPhaseTransfers = 0;

        // Initializing the access pointer for iterating inside memory
        // it also keeps track of the last accessed memory location, in case of incomplete block/ fragmented disk, which need not be the last memory location
        int memIndex = 0;

        //------------------------------PARTITION READ PHASE-----------------------------------
        // Read into memory

        // If disk is empty, no blocks to read/write hence don't include them in disk cost
        if (currDiskSize != 0)
        {
            // Increment the disk seeks counter for read sub-phase as need to seek only once to get the starting of the disk and then subsequent transfers follow
            readSubPhaseSeeks++;
        }

        // Iterate over the disk and bring each key into memory, block-wise
        for (int blockInd = 0; blockInd < currDiskSize; blockInd++)
        {
            // temporary representative of a single disk block to implement block-wise read
            vector<int> currReadBlock = inputDataDisk[blockInd];

            // keeping track of number of keys present in the block, which need not be equal to the max keys that can be stored in the block.
            int currReadKeysPerBlock = currReadBlock.size();

            // Increment read sub-phase transfers each time the block is read into memory
            readSubPhaseTransfers++;

            // Reading the block key-wise into the memory
            for (int readKeyIndex = 0; readKeyIndex < currReadKeysPerBlock; readKeyIndex++)
            {
                totMemory[memIndex++] = currReadBlock[readKeyIndex];
            }
        }

        // Printing/redirecting output to the corresponding files
        if (currDiskSize == 0)
        {
            (*costFileOut) << "The disk is empty and hence 0 blocks to seek or transfer" << '\n';
            (*costFileOut) << "\n\n";
        }
        (*costFileOut) << "---------------------READ SUB-PHASE--------------------------------" << '\n';
        (*costFileOut) << "Total Read Sub-phase seeks for Partition #" << currPartitionRank << " = " << readSubPhaseSeeks << '\n';
        (*costFileOut) << "Total Read Sub-phase transfers for Partition #" << currPartitionRank << " = " << readSubPhaseTransfers << '\n';
        (*costFileOut) << '\n';

        //----------------------------SORTING PHASE--------------------------------------
        // Sort within memory after reading the entire disk
        sort(totMemory.begin(), totMemory.begin() + memIndex);

        //--------------------------------WRITE BACK PHASE----------------------------------
        // Write-back in place for inputDataDisk

        // representative of the output buffer in the memory which gets written back to the disk block-wise
        vector<int> currWriteBlock;
        // currWriteBlock.reserve(totalKeys);

        // If disk empty, don't include disk cost
        if (currDiskSize != 0)
        {
            // Increment the disk seeks counter for write sub-phase as need to seek only once to get the starting of the disk and then subsequent transfers follow
            writeSubPhaseSeeks++;
        }

        // Iterator for accessing disk block-wise
        int blockInd = 0;

        // Iterating over the memory and writing keys to output buffer till it gets full
        for (int writeKeyIndex = 0; writeKeyIndex < memIndex; writeKeyIndex++)
        {
            currWriteBlock.push_back(totMemory[writeKeyIndex]);

            // Once full, write it to the disk
            if (currWriteBlock.size() == keysPerBlock)
            {
                inputDataDisk[blockInd++] = currWriteBlock;

                // Writing to the disk requires one transfer hence increment the write sub-phase transfers
                writeSubPhaseTransfers++;

                // Clear the buffer after writing to accomodate next set of keys
                currWriteBlock.clear();
            }
        }

        // flush the last block, if any.
        if (!currWriteBlock.empty())
        {
            inputDataDisk[blockInd++] = currWriteBlock;
            writeSubPhaseTransfers++;
            currWriteBlock.clear();
        }

        // Printing/redirecting output to respective files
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
            (*sortedFileOut) << "Block #" << blockPrintInd + 1 << " :-    ";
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

        // Calculating the total phase disk cost in terms of seeks and transfers
        phaseSeeks = readSubPhaseSeeks + writeSubPhaseSeeks;
        phaseTransfers = readSubPhaseTransfers + writeSubPhaseTransfers;

        (*costFileOut) << "--------------------OVERALL PHASE----------------------------------" << '\n';
        (*costFileOut) << "Total phase seeks for Partition #" << currPartitionRank << " = " << phaseSeeks << '\n';
        (*costFileOut) << "Total phase transfers for Partition #" << currPartitionRank << " = " << phaseTransfers << '\n';
        (*costFileOut) << "\n\n\n";

        // Calculating the total seeks and transfers for the entire algorithm
        totSeeks += phaseSeeks;
        totTransfers += phaseTransfers;

        return;
    }

    // Left Right and Pivot matching partitions inside the disk for partition phase
    vector<vector<int>> leftPartitionDisk, rightPartitionDisk, equalPartitionDisk;

    // Initializing the partition and merge sub-phase disk cost variables
    int partitionReadSubPhaseSeeks = 0, partitionWriteSubPhaseSeeks = 0, mergeWriteSubPhaseSeeks = 0, mergeReadSubPhaseSeeks = 0, partitionReadSubPhaseTransfers = 0, partitionWriteSubPhaseTransfers = 0, mergeReadSubPhaseTransfers = 0, mergeWriteSubPhaseTransfers = 0;

    // A check variable used to handle caching pivot. The pivot needs to be cached in the memory for partitioning the intermediate batches of blocks
    // However this caching is done only once for each partition pass so the flag turns true after the first caching
    bool pivotFlag = false;

    // Representative of the pivot
    int currPivot;

    //--------------------------------------------PARTITION PHASE--------------------------------------------------
    // Using first 3 blocks from the total m blocks memory, as output buffers for each of the three partitions
    // Hence reading the blocks from the disk uses m-3 blocks in the memory
    // Respective starting positions for the output buffers are initialized
    int leftPartitionIndex = 0, rightPartitionIndex = keysPerBlock, equalPartitionIndex = 2 * keysPerBlock;

    // Iterating over the disk for batches of m-3 blocks at a time
    for (int blockInd = 0; blockInd < currDiskSize; blockInd += totMemBlocks - 3)
    {
        // Increment the read sub-phase disk seeks for every batch of m-3 blocks
        // Since at the time of processing them, we write them to the disk, which moves the disk head to the write location
        // Hence seek again for the next batch of m-3 blocks
        partitionReadSubPhaseSeeks++;

        //--------------------------------------READ SUB-PHASE--------------------------------------

        // Since first three blocks are reserved as output buffers, the starting index of the blocks used for reading is 3*block size(in number of keys)
        // Representative of the memory iterator, which also keeps track of the last accessed memory location, which need not be the last memory location in case of incomplete block/fragmented disk
        int memIndex = 3 * keysPerBlock;

        // Iterate over a single batch of m-3 blocks and read them into the memory
        for (int blockOffset = 0; (blockOffset < totMemBlocks - 3) && ((blockInd + blockOffset) < currDiskSize); blockOffset++)
        {
            // Increment the read sub-phase disk transfers as reads happen block-wise in memory
            partitionReadSubPhaseTransfers++;

            // Representative of a single block of disk
            vector<int> currReadBlock = inputDataDisk[blockInd + blockOffset];

            // keeping track of number of keys present in the block, which need not be equal to the max keys that can be stored in the block.
            int currReadKeysPerBlock = currReadBlock.size();

            // Iterating over a single block key-wise to copy it to memory
            for (int readKeyIndex = 0; readKeyIndex < currReadKeysPerBlock; readKeyIndex++)
            {
                totMemory[memIndex++] = currReadBlock[readKeyIndex];
            }
        }

        // Caching the pivot
        // Check if it is the first time caching the pivot
        if (!pivotFlag)
        {
            // Pivot is taken to be the first top most key of the first block of the disk which is at the 4h block inside memory
            // Caching it at the 3rd block, which is anyway used to buffer the keys which are equal to the pivot
            totMemory[2 * keysPerBlock] = totMemory[3 * keysPerBlock];
            currPivot = totMemory[2 * keysPerBlock];

            // Make sure caching doesn't happen twice
            pivotFlag = true;
        }

        // Partitioning the memory

        // Representative of the output buffer which will be written to the disk
        vector<int> currWriteBlock;
        // currWriteBlock.reserve(keysPerBlock);

        // Iterating over the memory to partition it based on the key value with respect to pivot value
        for (int memPartitionIndex = 3 * keysPerBlock; memPartitionIndex < memIndex; memPartitionIndex++)
        {
            // if key value is strictly less than pivot value, then it belongs to left partition
            if (totMemory[memPartitionIndex] < currPivot)
            {
                // First writing it to the output buffer present in the memory
                totMemory[leftPartitionIndex++] = totMemory[memPartitionIndex];

                // If the output buffer is full, (checked by the index value if it is equal to the block size(in number of keys)), flush the buffer into the left partition disk
                if (leftPartitionIndex == keysPerBlock)
                {
                    // Copy the output buffer into the representative block of the disk
                    for (int writeKeyIndex = 0; writeKeyIndex < keysPerBlock; writeKeyIndex++)
                    {
                        currWriteBlock.push_back(totMemory[writeKeyIndex]);
                    }
                    // Write the block to left partition disk
                    leftPartitionDisk.push_back(currWriteBlock);

                    // Increment the write sub-phase disk seeks and transfers
                    partitionWriteSubPhaseSeeks++;
                    partitionWriteSubPhaseTransfers++;

                    // After flushing the buffer, set the Iterator back to starting position
                    leftPartitionIndex = 0;

                    // Clear the output buffer after flushing
                    currWriteBlock.clear();
                }
            }

            // If the key value is equal to the pivot value
            else if (totMemory[memPartitionIndex] == currPivot)
            {
                // First writing it to the output buffer present in the memory
                totMemory[equalPartitionIndex++] = totMemory[memPartitionIndex];

                // If the output buffer is full, (checked by the index value if it is equal to the block size(in number of keys)), flush the buffer into the equal partition disk
                if (equalPartitionIndex == 3 * keysPerBlock)
                {
                    // Copy the output buffer into the representative block of the disk
                    for (int writeKeyIndex = 2 * keysPerBlock; writeKeyIndex < 3 * keysPerBlock; writeKeyIndex++)
                    {
                        currWriteBlock.push_back(totMemory[writeKeyIndex]);
                    }
                    // Write the block to equal partition disk
                    equalPartitionDisk.push_back(currWriteBlock);

                    // Increment the write sub-phase disk seeks and transfers
                    partitionWriteSubPhaseSeeks++;
                    partitionWriteSubPhaseTransfers++;

                    // After flushing the buffer, set the Iterator back to starting position
                    equalPartitionIndex = 2 * keysPerBlock;

                    // Clear the output buffer after flushing
                    currWriteBlock.clear();
                }
            }

            // If the key value is strictly greater than the pivot value
            else
            {
                // First writing it to the output buffer present in the memory
                totMemory[rightPartitionIndex++] = totMemory[memPartitionIndex];

                // If the output buffer is full, (checked by the index value if it is equal to the block size(in number of keys)), flush the buffer into the right partition disk
                if (rightPartitionIndex == 2 * keysPerBlock)
                {
                    // Copy the output buffer into the representative block of the disk
                    for (int writeKeyIndex = keysPerBlock; writeKeyIndex < 2 * keysPerBlock; writeKeyIndex++)
                    {
                        currWriteBlock.push_back(totMemory[writeKeyIndex]);
                    }
                    // Write the block to equal partition disk
                    rightPartitionDisk.push_back(currWriteBlock);

                    // Increment the write sub-phase disk seeks and transfers
                    partitionWriteSubPhaseSeeks++;
                    partitionWriteSubPhaseTransfers++;

                    // After flushing the buffer, set the Iterator back to starting position
                    rightPartitionIndex = keysPerBlock;

                    // Clear the output buffer after flushing
                    currWriteBlock.clear();
                }
            }
        }
    }

    // flush the left and right output buffers in the memory for the last block
    // Representative of the output buffer that is written to disk
    vector<int> currWriteBlock;
    // currWriteBlock.reserve(keysPerBlock);

    // If the output buffer in memory is not empty, but also not full
    if (leftPartitionIndex != 0)
    {
        // Copy the keys to the output buffer
        for (int writeKeyIndex = 0; writeKeyIndex < leftPartitionIndex; writeKeyIndex++)
        {
            currWriteBlock.push_back(totMemory[writeKeyIndex]);
        }
        // Write the output buffer to the left partition disk
        leftPartitionDisk.push_back(currWriteBlock);

        // Increment the write sub-phase disk seeks and transfers
        partitionWriteSubPhaseSeeks++;
        partitionWriteSubPhaseTransfers++;

        // After flushing the buffer, set the Iterator back to starting position
        leftPartitionIndex = 0;

        // Clear the output buffer after flushing
        currWriteBlock.clear();
    }
    if (rightPartitionIndex != keysPerBlock)
    {
        for (int writeKeyIndex = keysPerBlock; writeKeyIndex < rightPartitionIndex; writeKeyIndex++)
        {
            currWriteBlock.push_back(totMemory[writeKeyIndex]);
        }
        // Write the output buffer to the right partition disk
        rightPartitionDisk.push_back(currWriteBlock);

        // Increment the write sub-phase disk seeks and transfers
        partitionWriteSubPhaseSeeks++;
        partitionWriteSubPhaseTransfers++;

        // After flushing the buffer, set the Iterator back to starting position
        rightPartitionIndex = keysPerBlock;

        // Clear the output buffer after flushing
        currWriteBlock.clear();
    }
    if (equalPartitionIndex != 2 * keysPerBlock)
    {
        for (int writeKeyIndex = 2 * keysPerBlock; writeKeyIndex < equalPartitionIndex; writeKeyIndex++)
        {
            currWriteBlock.push_back(totMemory[writeKeyIndex]);
        }
        // Write the output buffer to the equal partition disk
        equalPartitionDisk.push_back(currWriteBlock);

        // Increment the write sub-phase disk seeks and transfers
        partitionWriteSubPhaseSeeks++;
        partitionWriteSubPhaseTransfers++;

        // After flushing the buffer, set the Iterator back to starting position
        equalPartitionIndex = 2 * keysPerBlock;

        // Clear the output buffer after flushing
        currWriteBlock.clear();
    }

    //-----------------------------PRINTING/REDIRECTING OUTPUT TO RESPECTIVE FILES--------------------------------

    // Initializing sizes of the disks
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

    //-------------------------------------RECURSION PHASE OF SORTING LEFT ANF RIGHT PARTITIONS-----------------------------------------
    // Recursively sort the left and right partitions
    externalQuickSort(leftPartitionDisk, totMemory);
    externalQuickSort(rightPartitionDisk, totMemory);

    //------------------------------MERGE PHASE AFTER RECURSIVE CALLS FINISH----------------------------------------------------
    // Merge the sorted left and right partitions by sequentially bringing them into memory

    // Initializing iterators for accessing the blocks in disk and keys in memory respectively
    // They also keep track of last accessed block in disk and last accessed key in memory, in case of incomplete block/fragmented disk
    int writeBlockIndex = 0;
    int memMergeOutputBufferInd = 0;

    // Representative of the left partition disk size(in blocks)
    int leftPartitionDiskSize = leftPartitionDisk.size();
    // inputDataDisk.clear();

    // Using 1 block as output buffer in memory, hence keeping m-1 blocks for reading the disk
    for (int readBlockInd = 0; readBlockInd < leftPartitionDiskSize; readBlockInd += totMemBlocks - 1)
    {
        // Increment the read sub-phase disk seeks as seek only once for each batch of m-1 blocks
        // During the processing, the buffers are also flushed into the disk hence disk head moves to the write location
        // So seek again for the next batch of m-1 blocks
        mergeReadSubPhaseSeeks++;

        // Iterator for accessing the keys in memory, put to the starting position of read blocks = 2nd block
        // Also keeps track of the last accessed memory location
        int memIndex = keysPerBlock;

        // Read the batch of m-1 blocks, block-wise into the  memory
        for (int readBlockOffset = 0; (readBlockOffset < totMemBlocks - 1) && ((readBlockInd + readBlockOffset) < leftPartitionDiskSize); readBlockOffset++)
        {
            // Increment the read sub-phase disk transfers as and when a block is read into the memory
            mergeReadSubPhaseTransfers++;

            // Representative of a single block of disk
            vector<int> currReadBlock = leftPartitionDisk[readBlockInd + readBlockOffset];

            // Keeping track of the number of keys in each block
            int currKeysPerBlock = currReadBlock.size();

            // Iterating key-wise over a single block to read it into memory
            for (int readKeyIndex = 0; readKeyIndex < currKeysPerBlock; readKeyIndex++)
            {
                totMemory[memIndex++] = currReadBlock[readKeyIndex];
            }
        }

        // flush the memory to inputDataDisk

        // for (int memKeyIndex = 0; memKeyIndex < memIndex; memKeyIndex++)
        // {
        //     currWriteBlock.push_back(totMemory[memKeyIndex]);
        //     if (currWriteBlock.size() == keysPerBlock)
        //     {
        //         inputDataDisk[writeBlockIndex++] = currWriteBlock;

        //         mergeWriteSubPhaseTransfers++;
        //         // inputDataDisk.push_back(currWriteBlock);
        //         currWriteBlock.clear();
        //     }
        // }

        // Increment the write sub-phase disk seeks for each batch of m-1 blocks
        mergeWriteSubPhaseSeeks++;

        // Iterating over the memory and writing keys to output buffer
        for (int memKeyIndex = keysPerBlock; memKeyIndex < memIndex; memKeyIndex++)
        {
            // First write the keys into memory output buffer
            totMemory[memMergeOutputBufferInd++] = totMemory[memKeyIndex];

            // If the memory output buffer is full, flush it to the disk
            if (memMergeOutputBufferInd == keysPerBlock)
            {
                // Copy the output buffer key-wise
                for (int writeKeyIndex = 0; writeKeyIndex < keysPerBlock; writeKeyIndex++)
                {
                    currWriteBlock.push_back(totMemory[writeKeyIndex]);
                }
                // Write the output buffer to disk
                inputDataDisk[writeBlockIndex++] = currWriteBlock;

                // Increment write sub-phase transfers after flushing the output buffer
                mergeWriteSubPhaseTransfers++;

                // Reset the index to the starting position after flushing the output buffer
                memMergeOutputBufferInd = 0;

                // Clear the output buffer after flushing
                currWriteBlock.clear();
            }
        }
    }

    // Representative of the equal partition disk size(in blocks)
    int equalPartitionDiskSize = equalPartitionDisk.size();

    // Using 1 block as output buffer in memory, hence keeping m-1 blocks for reading the disk
    for (int readBlockInd = 0; readBlockInd < equalPartitionDiskSize; readBlockInd += totMemBlocks - 1)
    {
        // Increment the read sub-phase disk seeks as seek only once for each batch of m-1 blocks
        // During the processing, the buffers are also flushed into the disk hence disk head moves to the write location
        // So seek again for the next batch of m-1 blocks
        mergeReadSubPhaseSeeks++;

        // Iterator for accessing the keys in memory, put to the starting position of read blocks = 2nd block
        // Also keeps track of the last accessed memory location
        int memIndex = keysPerBlock;

        // Read the batch of m-1 blocks, block-wise into the  memory
        for (int readBlockOffset = 0; (readBlockOffset < totMemBlocks - 1) && ((readBlockInd + readBlockOffset) < equalPartitionDiskSize); readBlockOffset++)
        {
            // Increment the read sub-phase disk transfers as and when a block is read into the memory
            mergeReadSubPhaseTransfers++;

            // Representative of a single block of disk
            vector<int> currReadBlock = equalPartitionDisk[readBlockInd + readBlockOffset];

            // Keeping track of the number of keys in each block
            int currKeysPerBlock = currReadBlock.size();

            // Iterating key-wise over a single block to read it into memory
            for (int readKeyIndex = 0; readKeyIndex < currKeysPerBlock; readKeyIndex++)
            {
                totMemory[memIndex++] = currReadBlock[readKeyIndex];
            }
        }
        // flush the memory to inputDataDisk

        // for (int memKeyIndex = 0; memKeyIndex < memIndex; memKeyIndex++)
        // {
        //     currWriteBlock.push_back(totMemory[memKeyIndex]);
        //     if (currWriteBlock.size() == keysPerBlock)
        //     {
        //         inputDataDisk[writeBlockIndex++] = currWriteBlock;
        //         mergeWriteSubPhaseTransfers++;
        //         // inputDataDisk.push_back(currWriteBlock);
        //         currWriteBlock.clear();
        //     }
        // }

        // Increment the write sub-phase disk seeks for each batch of m-1 blocks
        mergeWriteSubPhaseSeeks++;

        // Iterating over the memory and writing keys to output buffer
        for (int memKeyIndex = keysPerBlock; memKeyIndex < memIndex; memKeyIndex++)
        {
            // First write the keys into memory output buffer
            totMemory[memMergeOutputBufferInd++] = totMemory[memKeyIndex];

            // If the memory output buffer is full, flush it to the disk
            if (memMergeOutputBufferInd == keysPerBlock)
            {
                // Copy the output buffer key-wise
                for (int writeKeyIndex = 0; writeKeyIndex < keysPerBlock; writeKeyIndex++)
                {
                    currWriteBlock.push_back(totMemory[writeKeyIndex]);
                }
                // Write the output buffer to disk
                inputDataDisk[writeBlockIndex++] = currWriteBlock;

                // Increment write sub-phase transfers after flushing the output buffer
                mergeWriteSubPhaseTransfers++;

                // Reset the index to the starting position after flushing the output buffer
                memMergeOutputBufferInd = 0;

                // Clear the output buffer after flushing
                currWriteBlock.clear();
            }
        }
    }

    // Representative of the right partition disk size(in blocks)
    int rightPartitionDiskSize = rightPartitionDisk.size();

    // Using 1 block as output buffer in memory, hence keeping m-1 blocks for reading the disk
    for (int readBlockInd = 0; readBlockInd < rightPartitionDiskSize; readBlockInd += totMemBlocks - 1)
    {
        // Increment the read sub-phase disk seeks as seek only once for each batch of m-1 blocks
        // During the processing, the buffers are also flushed into the disk hence disk head moves to the write location
        // So seek again for the next batch of m-1 blocks
        mergeReadSubPhaseSeeks++;

        // Iterator for accessing the keys in memory, put to the starting position of read blocks = 2nd block
        // Also keeps track of the last accessed memory location
        int memIndex = keysPerBlock;

        // Read the batch of m-1 blocks, block-wise into the  memory
        for (int readBlockOffset = 0; (readBlockOffset < totMemBlocks - 1) && ((readBlockInd + readBlockOffset) < rightPartitionDiskSize); readBlockOffset++)
        {
            // Increment the read sub-phase disk transfers as and when a block is read into the memory
            mergeReadSubPhaseTransfers++;

            // Representative of a single block of disk
            vector<int> currReadBlock = rightPartitionDisk[readBlockInd + readBlockOffset];

            // Keeping track of the number of keys in each block
            int currKeysPerBlock = currReadBlock.size();

            // Iterating key-wise over a single block to read it into memory
            for (int readKeyIndex = 0; readKeyIndex < currKeysPerBlock; readKeyIndex++)
            {
                totMemory[memIndex++] = currReadBlock[readKeyIndex];
            }
        }
        // flush the memory to inputDataDisk

        // for (int memKeyIndex = 0; memKeyIndex < memIndex; memKeyIndex++)
        // {
        //     currWriteBlock.push_back(totMemory[memKeyIndex]);
        //     if (currWriteBlock.size() == keysPerBlock)
        //     {
        //         inputDataDisk[writeBlockIndex++] = currWriteBlock;
        //         mergeWriteSubPhaseTransfers++;
        //         // inputDataDisk.push_back(currWriteBlock);
        //         currWriteBlock.clear();
        //     }
        // }

        // Increment the write sub-phase disk seeks for each batch of m-1 blocks
        mergeWriteSubPhaseSeeks++;

        // Iterating over the memory and writing keys to output buffer
        for (int memKeyIndex = keysPerBlock; memKeyIndex < memIndex; memKeyIndex++)
        {
            // First write the keys into memory output buffer
            totMemory[memMergeOutputBufferInd++] = totMemory[memKeyIndex];

            // If the memory output buffer is full, flush it to the disk
            if (memMergeOutputBufferInd == keysPerBlock)
            {
                // Copy the output buffer key-wise
                for (int writeKeyIndex = 0; writeKeyIndex < keysPerBlock; writeKeyIndex++)
                {
                    currWriteBlock.push_back(totMemory[writeKeyIndex]);
                }
                // Write the output buffer to disk
                inputDataDisk[writeBlockIndex++] = currWriteBlock;

                // Increment write sub-phase transfers after flushing the output buffer
                mergeWriteSubPhaseTransfers++;

                // Reset the index to the starting position after flushing the output buffer
                memMergeOutputBufferInd = 0;

                // Clear the output buffer after flushing
                currWriteBlock.clear();
            }
        }
    }

    // Flush the last block if it is not empty
    if (memMergeOutputBufferInd != 0)
    {
        // inputDataDisk[writeBlockIndex++] = currWriteBlock;
        // mergeWriteSubPhaseTransfers++;
        // // inputDataDisk.push_back(currWriteBlock);
        // currWriteBlock.clear();

        // Copy the keys into output buffer
        for (int writeKeyIndex = 0; writeKeyIndex < memMergeOutputBufferInd; writeKeyIndex++)
        {
            currWriteBlock.push_back(totMemory[writeKeyIndex]);
        }
        // Write the output buffer to disk
        inputDataDisk[writeBlockIndex++] = currWriteBlock;

        // Increment write sub-phase transfers after flushing the output buffer
        mergeWriteSubPhaseTransfers++;

        // Reset the index to the starting position after flushing the output buffer
        memMergeOutputBufferInd = 0;

        // Clear the output buffer after flushing
        currWriteBlock.clear();
    }

    //-----------------------------PRINTING/REDIRECTING THE OUTPUT INTO RESPECTIVE FILES-------------------------------------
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

    // Calculating total phase disk seeks and transfers
    phaseSeeks = partitionReadSubPhaseSeeks + partitionWriteSubPhaseSeeks + mergeReadSubPhaseSeeks + mergeWriteSubPhaseSeeks;
    phaseTransfers = partitionReadSubPhaseTransfers + partitionWriteSubPhaseTransfers + mergeReadSubPhaseTransfers + mergeWriteSubPhaseTransfers;

    // Calculating total disk seeks and transfers for the entire algorithm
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

    // Error handling for whether the input in the command line is consistent with what is expected
    if (argc != 6)
    {
        cout << "Usage : ./program-name input-file n k b m\n";
        return 1;
    }

    // Initializing the input and output variables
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

    // Error handling for positive inputs constraint
    if (totalKeys <= 0 || keySize <= 0 || blockSize <= 0 || totMemBlocks <= 0)
    {
        cout << "Error : All numeric values must be positive\n";
        return 1;
    }

    // Error handling for block should hold atleast one key
    if (blockSize < keySize)
    {
        cout << "Error : Block size must be greater than or equal key size to store atleast one key in it\n";
        return 1;
    }

    // Error handling for total memory size(in blocks) should be greater than 3 since 3 blocks are used as output buffers and not for reading during the partition phase
    if (totMemBlocks <= 3)
    {
        cout << "Error : Memory must be atleast 4 blocks for partitioning. 1 read buffer block + 3 output buffer blocks\n";
        return 1;
    }

    // Initializing file descriptors
    ifstream inputFile(inputFileName);
    ofstream partitionFile("partitionFile.txt");
    ofstream costFile("costFile.txt");
    ofstream sortedFile("sortedFile.txt");

    // If file exists, then the output stream is the file descriptor otherwise it is std out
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

    // Error handling for whether the input file is valid or not
    if (!inputFile)
    {
        cout << "Error in opening the input file" << '\n';
        return 1;
    }

    // Disk containing the data
    vector<vector<int>> inputDiskData;
    inputDiskData.reserve(totalBlocks);

    // Iterator for reading content from input file into the disk
    string currLine;

    // Representative of a single block in disk
    vector<int> currBlock;
    currBlock.reserve(keysPerBlock);

    // total key counter for checking key count in input file
    int totKeysInFile = 0;

    // Reading the input file into the disk
    while (getline(inputFile, currLine))
    {
        int currKey = stoi(currLine);
        totKeysInFile++;
        // Error handling if the key is not in the specified range
        if (currKey > 100000 || currKey < -100000)
        {
            cout << "Key #" << totKeysInFile << "is" << currKey << "is an outlier" << '\n';
            return 1;
        }
        currBlock.push_back(currKey);

        // If block full then write to the disk
        if (currBlock.size() == keysPerBlock)
        {
            inputDiskData.push_back(currBlock);

            // Clear the block after flushing into the disk
            currBlock.clear();
        }
    }

    // Flush the last block if partially full
    if (!currBlock.empty())
    {
        inputDiskData.push_back(currBlock);
    }

    // Error handling if the number of keys in the input command don't match the total key count in the input file
    if (totKeysInFile != totalKeys)
    {
        cout << "Error : Number of keys in the input file are not equal to total keys provided in the input argument\n";
        return 1;
    }

    // Memory initialization
    vector<int> totMemory(totMemBlocks * keysPerBlock);

    // Disk aware recursive quicksort function call
    externalQuickSort(inputDiskData, totMemory);

    // Closing/Force flushing the files
    partitionFile.close();
    costFile.close();
    sortedFile.close();

    // Displaying the output from the files to the terminal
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

    // Displaying the final sorted output in the disk format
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

    // Displaying the total partition passes
    cout << "*******************************************************************" << '\n';
    cout << "*" << "                       TOTAL PARTITION PASSES                    " << "*" << '\n';
    cout << "*******************************************************************" << '\n';
    cout << "Total partition passes = " << totPartitionPasses << '\n';
    cout << "\n\n";

    // Displaying the total disk seeks and transfers for the entire algorithm
    cout << "*******************************************************************" << '\n';
    cout << "*" << "                TOTAL DISK SEEKS AND TRANSFERS                   " << "*" << '\n';
    cout << "*******************************************************************" << '\n';
    cout << "Total final seeks = " << totSeeks << '\n';
    cout << "Total final transfers = " << totTransfers << '\n';
    cout << "\n\n";
    return 0;
}
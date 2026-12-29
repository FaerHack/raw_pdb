// Copyright 2011-2022, Molecular Matters GmbH <office@molecular-matters.com>
// See LICENSE.txt for licensing details (2-clause BSD License: https://opensource.org/licenses/BSD-2-Clause)

#include "PDB_PCH.h"
#include "PDB.h"
#include "PDB_Types.h"
#include "PDB_Util.h"
#include "PDB_RawFile.h"
#include "Foundation/PDB_PointerUtil.h"
#include <cstddef>


namespace
{
	// ------------------------------------------------------------------------------------------------
	// ------------------------------------------------------------------------------------------------
	PDB_NO_DISCARD static uint32_t ReadUInt32AtOffset(const void* data, size_t offset) PDB_NO_EXCEPT
	{
		uint32_t value = 0u;
		memcpy(&value, PDB::Pointer::Offset<const void*>(data, offset), sizeof(value));
		return value;
	}

	// ------------------------------------------------------------------------------------------------
	// ------------------------------------------------------------------------------------------------
	PDB_NO_DISCARD static uint32_t ReadDirectoryBlockIndex(const void* data, const PDB::SuperBlock* superBlock, size_t blockSize, size_t indicesPerBlock, size_t index) PDB_NO_EXCEPT
	{
		const uint32_t indexBlock = superBlock->directoryBlockIndices[index / indicesPerBlock];
		const size_t offset = static_cast<size_t>(indexBlock) * blockSize + (index % indicesPerBlock) * sizeof(uint32_t);
		return ReadUInt32AtOffset(data, offset);
	}

	// ------------------------------------------------------------------------------------------------
	// ------------------------------------------------------------------------------------------------
	PDB_NO_DISCARD static uint32_t ReadDirectoryUInt32(const void* data, const PDB::SuperBlock* superBlock, size_t blockSize, size_t indicesPerBlock, size_t elementIndex) PDB_NO_EXCEPT
	{
		const uint32_t directoryBlock = ReadDirectoryBlockIndex(data, superBlock, blockSize, indicesPerBlock, elementIndex / indicesPerBlock);
		const size_t offset = static_cast<size_t>(directoryBlock) * blockSize + (elementIndex % indicesPerBlock) * sizeof(uint32_t);
		return ReadUInt32AtOffset(data, offset);
	}
}


// ------------------------------------------------------------------------------------------------
// ------------------------------------------------------------------------------------------------
PDB_NO_DISCARD PDB::ErrorCode PDB::ValidateFile(const void* data, size_t size) PDB_NO_EXCEPT
{
	// validate whether there is enough size for the super block
	if (!data || size < sizeof(SuperBlock))
	{
		return ErrorCode::InvalidDataSize;
	}
	// validate the super block
	const SuperBlock* superBlock = Pointer::Offset<const SuperBlock*>(data, 0u);
	{
		// validate header magic
		if (memcmp(superBlock->fileMagic, SuperBlock::MAGIC, sizeof(SuperBlock::MAGIC)) != 0)
		{
			return ErrorCode::InvalidSuperBlock;
		}

		// validate block size and count
		const size_t blockSize = superBlock->blockSize;
		const size_t blockCount = superBlock->blockCount;
		if (blockSize < sizeof(uint32_t) || (blockSize % sizeof(uint32_t)) != 0u || blockCount == 0u)
		{
			return ErrorCode::InvalidSuperBlock;
		}

		// validate whether enough size is provided for the PDB file
		// blockCount * blockSize is the size of the PDB file on disk
		if (blockCount > size / blockSize)
		{
			return ErrorCode::InvalidDataSize;
		}

		// validate free block map.
		// the free block map should always reside at either index 1 or 2.
		if (superBlock->freeBlockMapIndex != 1u && superBlock->freeBlockMapIndex != 2u)
		{
			return ErrorCode::InvalidFreeBlockMap;
		}

		// validate the stream directory and its block indices
		const size_t directorySize = superBlock->directorySize;
		if (directorySize < sizeof(uint32_t) || directorySize > size)
		{
			return ErrorCode::InvalidDataSize;
		}

		const size_t directoryBlockCount = (directorySize - 1u) / blockSize + 1u;
		if (directoryBlockCount > 0xFFFFFFFFu / sizeof(uint32_t))
		{
			return ErrorCode::InvalidDataSize;
		}

		const size_t directoryIndicesSize = directoryBlockCount * sizeof(uint32_t);
		const size_t directoryIndexBlockCount = (directoryIndicesSize - 1u) / blockSize + 1u;
		const size_t directoryBlockIndicesOffset = offsetof(SuperBlock, directoryBlockIndices);
		const size_t superBlockLimit = (blockSize < size) ? blockSize : size;
		if (superBlockLimit <= directoryBlockIndicesOffset ||
			directoryIndexBlockCount > (superBlockLimit - directoryBlockIndicesOffset) / sizeof(uint32_t))
		{
			return ErrorCode::InvalidSuperBlock;
		}

		for (size_t i = 0u; i < directoryIndexBlockCount; ++i)
		{
			const uint32_t indexBlock = superBlock->directoryBlockIndices[i];
			if (indexBlock == 0u || indexBlock >= blockCount)
			{
				return ErrorCode::InvalidStream;
			}
		}

		const size_t indicesPerBlock = blockSize / sizeof(uint32_t);
		for (size_t i = 0u; i < directoryBlockCount; ++i)
		{
			const uint32_t directoryBlock = ReadDirectoryBlockIndex(data, superBlock, blockSize, indicesPerBlock, i);
			if (directoryBlock == 0u || directoryBlock >= blockCount)
			{
				return ErrorCode::InvalidStream;
			}
		}

		const uint32_t streamCount = ReadDirectoryUInt32(data, superBlock, blockSize, indicesPerBlock, 0u);
		const size_t maxStreamEntries = (directorySize - sizeof(uint32_t)) / sizeof(uint32_t);
		if (streamCount > size || streamCount > maxStreamEntries)
		{
			return ErrorCode::InvalidStream;
		}

		size_t remainingBlockIndices = maxStreamEntries - streamCount;
		size_t blockListIndex = 1u + static_cast<size_t>(streamCount);
		for (uint32_t i = 0u; i < streamCount; ++i)
		{
			const uint32_t streamSize = ReadDirectoryUInt32(data, superBlock, blockSize, indicesPerBlock, 1u + static_cast<size_t>(i));
			if (streamSize == NilPageSize || streamSize == 0u)
			{
				continue;
			}

			const size_t streamBlockCount = (static_cast<size_t>(streamSize) - 1u) / blockSize + 1u;
			if (streamBlockCount > remainingBlockIndices)
			{
				return ErrorCode::InvalidStream;
			}

			for (size_t j = 0u; j < streamBlockCount; ++j)
			{
				const uint32_t streamBlock = ReadDirectoryUInt32(data, superBlock, blockSize, indicesPerBlock, blockListIndex + j);
				if (streamBlock >= blockCount)
				{
					return ErrorCode::InvalidStream;
				}
			}

			blockListIndex += streamBlockCount;
			remainingBlockIndices -= streamBlockCount;
		}
	}

	return ErrorCode::Success;
}


// ------------------------------------------------------------------------------------------------
// ------------------------------------------------------------------------------------------------
PDB_NO_DISCARD PDB::RawFile PDB::CreateRawFile(const void* data) PDB_NO_EXCEPT
{
	return RawFile(data);
}

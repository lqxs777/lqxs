#include "spi_flash.h"
#include "Delay.h"

u16 W25QXX_TYPE = W25Q64;

/**
 * @brief			SPI���ŵ�GPIO��ʼ��
 * @detail
 * @param
 * @return
 * @note
*/
void W25QXX_Init(void)
{
	GPIO_InitTypeDef  GPIO_InitStructure;

  FLASH_SPI_CS_APBxClock_FUN(FLASH_SPI_CS_CLK|FLASH_SPI_SCK_CLK|
							FLASH_SPI_MISO_PIN|FLASH_SPI_MOSI_PIN, ENABLE);


	/* ����SPI�� CS���ţ���ͨIO���� */
	GPIO_InitStructure.GPIO_Pin = FLASH_SPI_CS_PIN;
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;
	GPIO_Init(FLASH_SPI_CS_PORT, &GPIO_InitStructure);

	/* ����SPI�� SCK����*/
	GPIO_InitStructure.GPIO_Pin = FLASH_SPI_SCK_PIN;
	GPIO_Init(FLASH_SPI_SCK_PORT, &GPIO_InitStructure);

	/* ����SPI�� MOSI����*/
	GPIO_InitStructure.GPIO_Pin = FLASH_SPI_MOSI_PIN;
	GPIO_Init(FLASH_SPI_MOSI_PORT, &GPIO_InitStructure);


	/* ����SPI�� MISO����*/
	GPIO_InitStructure.GPIO_Pin = FLASH_SPI_MISO_PIN;
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IPU;
	GPIO_Init(FLASH_SPI_MISO_PORT, &GPIO_InitStructure);

	/* ֹͣ�ź� FLASH: CS���Ÿߵ�ƽ*/
	SPI_FLASH_CS_HIGH();

	W25QXX_TYPE = W25QXX_ReadID();
//	if (W25QXX_TYPE == W25Q64)
//	{
//		printf("FlashID: %#x\r\n", W25QXX_TYPE);
//		printf("w25q64 ok\r\n");
//	}
}


/**
 * @brief 		����һ���ֽ�(ģʽ0)
 * @detail		
 * @param		dat����������ݣ�Ҫͬͨ������һ���ֽڵ�ʱ�򣬷��ͳ�ȥ
 * @return		ByteReceive��ͨ������һ���ֽڣ����յ�������

 * @note		CPOL=0������״̬ʱ��SCKλ�͵�ƽ
				CPHA=0��SCK��һ������(�൱��������)�������ݣ��ڶ�������(�൱���½���)�Ƴ�����

 * @note	  	��Ϊ����������SPI��������ͬʱ�������������������������SS�½��أ����Ƴ����ݡ���SCK�����أ�����������*/
uint8_t SPI1_ReadWriteByte(u8 dat)
{
	u8 i, read_data;

	SPI_FLASH_SCLK_HIGH(); //ʱ��������

	for (i = 0; i< 8; i++)
	{
		read_data <<= 1;

		if (0x80 == ((dat << i)&0x80))
		{
			SPI_FLASH_MOSI_HIGH();
		}
		else
		{
			 SPI_FLASH_MOSI_LOW();
		}
		SPI_FLASH_SCLK_LOW();	//����ʱ���ߣ��������������
		delay_us(1);
		SPI_FLASH_SCLK_HIGH();	//����ʱ���ߣ�׼����ȡ����

		if (GPIO_ReadInputDataBit(FLASH_SPI_MISO_PORT, FLASH_SPI_MISO_PIN))
		{
			read_data |= 0x01;
		}
	}

	SPI_FLASH_SCLK_HIGH();

	return read_data;
}




/**
 * @brief 		��ȡW25QXX��״̬�Ĵ���
 * @detail
 * @param
 * @return
 * @note			BIT7  6   5   4   3   2   1   0
							SPR   RV  TB BP2 BP1 BP0 WEL BUSY
							SPR:Ĭ��0,״̬�Ĵ�������λ,���WPʹ��
							TB,BP2,BP1,BP0:FLASH����д��������
							WEL:дʹ������
							BUSY:æ���λ(1,æ;0,����)
							Ĭ��:0x00
*/
uint8_t W25QXX_ReadSR(void)
{
	u8 byte = 0;
	SPI_FLASH_CS_LOW();	
	SPI1_ReadWriteByte(W25X_ReadStatusReg);
	byte = SPI1_ReadWriteByte(0xff);
	SPI_FLASH_CS_HIGH();

	return byte;
}



/**	
 * @brief 		дW25QXX״̬�Ĵ���
 * @detail		ֻ��SPR,TB,BP2,BP1,BP0(bit 7,5,4,3,2)����д!!!
 * @param
 * @return
 * @note
*/

/**
 * @brief 		W25QXXдʹ��
 * @detail		��WEL��λ
 * @param
 * @return
 * @note
*/
void W25QXX_Write_SR(u8 sr)
{
	SPI_FLASH_CS_LOW();
	SPI1_ReadWriteByte(W25X_WriteStatusReg);
	SPI1_ReadWriteByte(sr);
	SPI_FLASH_CS_HIGH();
}


/**
 * @brief 		W25QXXдʹ��
 * @detail		��WEL��λ
 * @param
 * @return
 * @note
*/
void W25QXX_Write_Enable(void)
{
	SPI_FLASH_CS_LOW();
	SPI1_ReadWriteByte(W25X_WriteEnable);
	SPI_FLASH_CS_HIGH();
}


/**
 * @brief 		W25QXXд��ֹ
 * @detail		��WEL����
 * @param
 * @return
 * @note
*/
void W25QXX_Write_Disable(void)
{
	SPI_FLASH_CS_LOW();
	SPI1_ReadWriteByte(W25X_WriteDisable);
	SPI_FLASH_CS_HIGH();
}



/**
 * @brief 		��ȡоƬID
 * @detail
 * @param
 * @return
 * @note			����ֵ����:
							0XEF13,��ʾоƬ�ͺ�ΪW25Q80
							0XEF14,��ʾоƬ�ͺ�ΪW25Q16
							0XEF15,��ʾоƬ�ͺ�ΪW25Q32
							0XEF16,��ʾоƬ�ͺ�ΪW25Q64
							0XEF17,��ʾоƬ�ͺ�ΪW25Q128
*/
u16 W25QXX_ReadID(void)
{
	u16 temp;
	SPI_FLASH_CS_LOW();
	SPI1_ReadWriteByte(W25X_ManufactDeviceID);
	SPI1_ReadWriteByte(0x00);
	SPI1_ReadWriteByte(0x00);
	SPI1_ReadWriteByte(0x00);
	temp |= (SPI1_ReadWriteByte(0xFF)<<8);
	temp |= SPI1_ReadWriteByte(0xFF);
	SPI_FLASH_CS_HIGH();

	return temp;
}


/**
 * @brief 		��ȡSPI FLASH
 * @detail		��ָ����ַ��ʼ��ȡָ�����ȵ�����
 * @param		pBuffer:���ݴ洢��
 * @param		ReadAddr:��ʼ��ȡ�ĵ�ַ(24bit)
 * @param		NumByteToRead:Ҫ��ȡ���ֽ���(���65535)
 * @return
 * @note
*/
void W25QXX_Read(u8 *pBuffer, u32 ReadAddr, u16 NumByteToRead)
{
	u16 i;
	SPI_FLASH_CS_LOW();
	SPI1_ReadWriteByte(W25X_ReadData);
	SPI1_ReadWriteByte((u8)(ReadAddr>>16));
	SPI1_ReadWriteByte((u8)(ReadAddr>>8));
	SPI1_ReadWriteByte((u8)ReadAddr);

	for (i=0; i<NumByteToRead; i++)
	{
		pBuffer[i] = SPI1_ReadWriteByte(0xff);
	}
	SPI_FLASH_CS_HIGH();
}



/**
 * @brief 		SPI��һҳ(0~65535)��д������256���ֽڵ�����
 * @detail		��ָ����ַ��ʼд�����256�ֽڵ�����
 * @param		pBuffer:���ݴ洢��
 * @param		WriteAddr:��ʼд��ĵ�ַ(24bit)
 * @param		NumByteToWrite:Ҫд����ֽ���(���256),������Ӧ�ó�����ҳ��ʣ���ֽ���!!!
 * @return
 * @note
*/
void W25QXX_Write_Page(u8 *pBuffer, u32 WriteAddr, u16 NumByteToWrite)
{
	u16 i;

	if (NumByteToWrite > 256)
		NumByteToWrite = 256;

	W25QXX_Write_Enable();	
	SPI_FLASH_CS_LOW();
	SPI1_ReadWriteByte(W25X_PageProgram);
	SPI1_ReadWriteByte((u8)(WriteAddr>>16));
	SPI1_ReadWriteByte((u8)(WriteAddr>>8));
	SPI1_ReadWriteByte((u8)WriteAddr);

	for (i=0; i<NumByteToWrite; i++)
	{
		SPI1_ReadWriteByte(pBuffer[i]);
	}
	SPI_FLASH_CS_HIGH();
	W25QXX_Wait_Busy();	

}



/**
 * @brief 		�޼���дSPI FLASH
 * @detail		����ȷ����д�ĵ�ַ��Χ�ڵ�����ȫ��Ϊ0XFF,�����ڷ�0XFF��д������ݽ�ʧ��!
 * @param		pBuffer:���ݴ洢��
 * @param		WriteAddr:��ʼд��ĵ�ַ(24bit)
 * @param		NumByteToWrite:Ҫд����ֽ���(���65535)
 * @return		CHECK OK

 * @note		�����Զ���ҳ����
				��ָ����ַ��ʼд��ָ�����ȵ�����,����Ҫȷ����ַ��Խ��!
*/
void W25QXX_Write_NoCheck(u8 *pBuffer, u32 WriteAddr, u16 NumByteToWrite)
{
	u16 pageremain;
	pageremain = 256 - WriteAddr%256;

	if (NumByteToWrite <= pageremain)
	{
		pageremain = NumByteToWrite;
	}

	while (1)
	{
		W25QXX_Write_Page(pBuffer, WriteAddr, pageremain);

		if (pageremain == NumByteToWrite)
		{
			break;
		}
		else
		{
			pBuffer += pageremain;
			WriteAddr += pageremain;

			NumByteToWrite -= pageremain;

			if (NumByteToWrite > 256)
			{
				pageremain = 256;
			}
			else
			{
				pageremain = NumByteToWrite;
			}
		}
	}
}




/**
 * @brief 		дSPI FLASH
 * @detail		��ָ����ַ��ʼд��ָ�����ȵ�����
 * @param		pBuffer:���ݴ洢��
 * @param		WriteAddr:��ʼд��ĵ�ַ(24bit)
 * @param		NumByteToWrite:Ҫд����ֽ���(���65535)
 * @return
 * @note		�ú�������������!
*/
u8 SPI_FLASH_BUFFER[4096];
void W25QXX_Write(u8 *pBuffer, u32 WriteAddr, u16 NumByteToWrite)
{
	u32 secpos;
	u16 secoff;
	u16 secremain;
 	u16 i;
	u8 * W25QXX_BUF;
	//printf("�н���128d��д����!\r\n");
#ifdef OS_CRITICAL_METHOD	 
    OS_CPU_SR cpu_sr=0;
	OS_ENTER_CRITICAL();	
#endif

#ifdef SRAMIN
	W25QXX_BUF=mymalloc(SRAMIN,4096);
	if(W25QXX_BUF==NULL)
	{
#ifdef OS_CRITICAL_METHOD	 	
		OS_EXIT_CRITICAL();		
#endif
		return ;
	}
#else
   	W25QXX_BUF=SPI_FLASH_BUFFER;
#endif
 	secpos=WriteAddr/4096;
	secoff=WriteAddr%4096;
	secremain=4096-secoff;
 	
 	if(NumByteToWrite<=secremain)secremain=NumByteToWrite;
	while(1)
	{
		W25QXX_Read(W25QXX_BUF,secpos*4096,4096);
		for(i=0;i<secremain;i++)
		{
			if(W25QXX_BUF[secoff+i]!=0XFF)break;
		}
		if(i<secremain)
		{
			W25QXX_Erase_Sector(secpos);	
			for(i=0;i<secremain;i++)	   	
			{
				W25QXX_BUF[i+secoff]=pBuffer[i];
			}
			W25QXX_Write_NoCheck(W25QXX_BUF,secpos*4096,4096);
		}else W25QXX_Write_NoCheck(pBuffer,WriteAddr,secremain);
		if(NumByteToWrite==secremain)break;
		else
		{
			secpos++;
			secoff=0;

		   	pBuffer+=secremain;  			
			WriteAddr+=secremain;			
		   	NumByteToWrite-=secremain;		
			if(NumByteToWrite>4096)secremain=4096;
			else secremain=NumByteToWrite;		
		}
	};
#ifdef SRAMIN
	myfree(SRAMIN,W25QXX_BUF);	
#endif

#ifdef OS_CRITICAL_METHOD	 	
	OS_EXIT_CRITICAL();			
#endif
}





/**
 * @brief 		��������оƬ
 * @detail		�ȴ�ʱ�䳬��...
 * @param
 * @return
 * @note
*/
void W25QXX_Erase_Chip(void)
{

	W25QXX_Write_Enable();
	W25QXX_Wait_Busy();

	
	SPI_FLASH_CS_LOW();		
	SPI1_ReadWriteByte(W25X_ChipErase);	
	SPI_FLASH_CS_HIGH();	

	
	W25QXX_Wait_Busy();
}




/**
 * @brief 		����һ������
 * @detail
 * @param			Dst_Addr:������ַ ����ʵ����������
 * @return
 * @note			����һ������������ʱ��:150ms
*/
void W25QXX_Erase_Sector(u32 Dst_Addr)
{
	W25QXX_Write_Enable();
	W25QXX_Wait_Busy();

	SPI_FLASH_CS_LOW();
	SPI1_ReadWriteByte(W25X_SectorErase);
	SPI1_ReadWriteByte((u8)(Dst_Addr >> 16));
	SPI1_ReadWriteByte((u8)(Dst_Addr >> 8));
	SPI1_ReadWriteByte((u8)Dst_Addr);
	SPI_FLASH_CS_HIGH();
	W25QXX_Wait_Busy();
}



/**
 * @brief 		�ȴ�����
 * @detail
 * @param
 * @return
 * @note
*/
void W25QXX_Wait_Busy(void)
{
	while ((W25QXX_ReadSR() & 0x01) == 0x01);	
}

/**
 * @brief 		�������ģʽ
 * @detail
 * @param
 * @return
 * @note
*/
void W25QXX_PowerDown(void)
{
	SPI_FLASH_CS_LOW();
	SPI1_ReadWriteByte(W25X_PowerDown);
	SPI_FLASH_CS_HIGH();
	delay_us(3);
}

/**
 * @brief 		����
 * @detail
 * @param
 * @return
 * @note
*/
void W25QXX_WAKEUP(void)
{
	SPI_FLASH_CS_LOW();
	SPI1_ReadWriteByte(W25X_ReleasePowerDown);
	SPI_FLASH_CS_HIGH();
	delay_us(3);
}

// #include "9851.h" 




// void Write(uint32_t Freq,FlagStatus Power_Flag,uint8_t Cmd)
// 	{	
// 		uint8_t i;
// 		uint32_t Sys_CLK=30000000;//30MHz			
// 		FlagStatus Multiplier_Flag;
		
// 		if(Freq<=1000000)Multiplier_Flag=Multiplier_DISABLE;
// 			else if(Freq>1000000)Multiplier_Flag=Multiplier_ENABLE;
// 		//2^32=4294967296
// 		if(Multiplier_Flag==Multiplier_ENABLE)Sys_CLK=180000000;//180MHz
// 		Freq=Freq*4294967296/Sys_CLK; //先乘法后除法，效率高；
// 		/*Figure 14*/
// 		W_CLK_0;
// 		FQ_UP_0;
// 		REST_0;
// 		REST_1;
// 		REST_0;
// 		W_CLK_1;
// 		W_CLK_0;
// 		FQ_UP_1;
// 		FQ_UP_0;
// 		//0~31
// 		for(i=0;i<32;i++)
// 			{
// 			 	if(Freq&0X1)
// 					Data_1;
// 					else Data_0;
// 				W_CLK_1;
// 				W_CLK_0;
// 				Freq>>=1;		
// 			}
// 		//32
// 		if(Multiplier_Flag==SET)
// 			Data_1;
// 			else Data_0;
// 		W_CLK_1;
// 		W_CLK_0;
// 		//33
// 		Data_0;
// 		W_CLK_1;
// 		W_CLK_0;
// 		//34
// 		if(Power_Flag==SET)
// 			Data_1;
// 			else Data_0;
// 		W_CLK_1;
// 		W_CLK_0;
// 		//35,36,37,38,39
// 		for(i=0;i<5;i++)
// 			{
// 			 	if(Cmd&0x0001)
// 					Data_1;
// 					else Data_0;
// 				W_CLK_1;
// 				W_CLK_0;
// 				Cmd>>=1;		
// 			}
// 	   	FQ_UP_1;
// 		FQ_UP_0;
// 	}	
	
	






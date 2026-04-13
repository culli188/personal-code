// The top of every source code file must include this line
#include "sierrachart.h"

// This line is required. Change the text within the quote
// marks to what you want to name your group of custom studies. 
SCDLLName("LEW Custom Studies DLL")

//LEW custom Volume Money Flow indicator. Calculates a histogram which oscillates between pos and neg values showing changes in trend. The values used for the moving
//average are composed of a contribution of percentage of price range move of an EMA of price range nmove, and a contribution of Volume as a percent of the volume moving average.
//The two values are summed together using a factor of the volume perc based on type of bar (for example, tick bars need a larger contribution from volume variance due to the 
//lower variance expected when comparing bars opf equal trade number vs a time based bar where volume varies significantly more.
SCSFExport scsf_LEWVMF(SCStudyInterfaceRef sc)
{
	// Section 1 - Set the configuration variables and defaults
	
	//Output Subgraphs and Subgraphs used for calculations to produce the output Subgraphs
	SCSubgraphRef SmoothedMAVmf 	= sc.Subgraph[0]; //Output as DRAWSTYLE_BAR (histogram) - Smoothed MA of the Vmf with an additional EMA
	SCSubgraphRef MAVmf 			= sc.Subgraph[1]; //EMA of the Vmf, used for background calculations
	SCSubgraphRef TRPerc 			= sc.Subgraph[2]; //True Range percent, used for background calculations
	SCSubgraphRef ABSTRPerc 		= sc.Subgraph[3]; //Absolute value of the True Range percent, used for background calculations
	SCSubgraphRef MAABSTRPerc 		= sc.Subgraph[4]; //Moving average of the True Range percent, used for background calculations
	SCSubgraphRef TRPercAsPercOfMA 	= sc.Subgraph[5]; //True Range Percent as a percent of the moving average, used for background calculations
	SCSubgraphRef MAVol 			= sc.Subgraph[6]; //Moving average of the volume, used for background calculations
	SCSubgraphRef VolAsPercOfMA 	= sc.Subgraph[7]; //Volume as a percent of the moving average of the volume, used for background calculations
	SCSubgraphRef Vmf 				= sc.Subgraph[8]; //TRPercAsPercOfMA +  VolAsPercOfMA, used for background calculations
	
	//Inputs
	SCInputRef ShortMADuration      = sc.Input[0];
	SCInputRef MediumMADuration     = sc.Input[1];
	SCInputRef LongMADuration      	= sc.Input[2];
	SCInputRef MAType            	= sc.Input[3];
	SCInputRef MA2Type            	= sc.Input[4];
	SCInputRef VolFactor			= sc.Input[5];
			
	if (sc.SetDefaults)
	{
		sc.GraphName = "LEW VMF";
		
		// During development set this flag to 1, so the DLL can be rebuilt without restarting Sierra Chart. When development is completed, set it to 0 to improve performance.
		sc.FreeDLL = 1;

		sc.AutoLoop = 1;  //Automatic looping is enabled. 
		
		//Output Subgraph
		SmoothedMAVmf.Name = "LEW VMF";
		SmoothedMAVmf.DrawStyle = DRAWSTYLE_BAR;
		SmoothedMAVmf.PrimaryColor = RGB (0, 255, 0);
		SmoothedMAVmf.SecondaryColor = RGB (255, 0, 0);
				
		//Input
		ShortMADuration.Name = "Short Moving Average Duration";
		ShortMADuration.SetInt(5);
		ShortMADuration.SetIntLimits(1,10);
		
		//Input
		MediumMADuration.Name = "Medium Moving Average Duration";
		MediumMADuration.SetInt(10);
		MediumMADuration.SetIntLimits(1,100);
		
		//Input
		LongMADuration.Name = "Long Moving Average Duration";
		LongMADuration.SetInt(126);
		LongMADuration.SetIntLimits(1,1000);
		
		//Input
		MAType.Name = "Moving Average Type";
		MAType.SetMovAvgType(MOVAVGTYPE_EXPONENTIAL);
		
		//Input
		MA2Type.Name = "Moving Average 2 Type";
		MA2Type.SetMovAvgType(MOVAVGTYPE_EXPONENTIAL);
		
		//Input
		VolFactor.Name = "Volume Factor";
		VolFactor.SetFloat(1.0f);
		VolFactor.SetFloatLimits(0.1, 10.0);
		
		return;
	}
		
	// Section 2 - Do data processing here
	
	//Set the starting index based on the number of bars needed for the long MA
	sc.DataStartIndex = LongMADuration.GetInt() - 1;
	int Index = sc.Index;
	
	//Calculate the True Range (as Last - Open) as a perc of the True Range Perc EMA	
	TRPerc[Index] = (sc.BaseDataIn[SC_LAST][Index] - sc.BaseDataIn[SC_OPEN][Index]) / sc.BaseDataIn[SC_LAST][Index];
	if (TRPerc[Index] < 0)
		ABSTRPerc[Index] = -1 * TRPerc[Index];
	else
		ABSTRPerc[Index] = TRPerc[Index];
	//True Range Perc EMA
	sc.MovingAverage(ABSTRPerc, MAABSTRPerc, MAType.GetMovAvgType(), LongMADuration.GetInt());
	//True Range as perc of the True Range Perc EMA
	TRPercAsPercOfMA[Index] = TRPerc[Index] / MAABSTRPerc[Index];
	
	//Volume as a Perc of the EMA
	sc.MovingAverage(sc.BaseDataIn[SC_VOLUME], MAVol, MAType.GetMovAvgType(), LongMADuration.GetInt());
	VolAsPercOfMA[Index] = sc.BaseDataIn[SC_VOLUME][Index] / MAVol[Index];
	if (TRPerc[Index] < 0)
		VolAsPercOfMA[Index] =  -1 * VolAsPercOfMA[Index];
	
	//VMF calculated as the sum of the True Range Perc as a perc of the EMA + the Volume as a perc of the EMA of the Volume (Vol uses VolFactor to add weight to the Volume contribution)
	Vmf[Index] = TRPercAsPercOfMA[Index] + (VolAsPercOfMA[Index] * VolFactor.GetFloat());
	sc.MovingAverage(Vmf, MAVmf, MA2Type.GetMovAvgType(), MediumMADuration.GetInt());
	sc.MovingAverage(MAVmf, SmoothedMAVmf, MA2Type.GetMovAvgType(), ShortMADuration.GetInt());
}

/*==========================================================================*/

SCSFExport scsf_LEWBidAskVMF(SCStudyInterfaceRef sc)
{
	// Section 1 - Set the configuration variables and defaults
	
	//Output Subgraphs and Subgraphs used for calculations to produce the output Subgraphs
	SCSubgraphRef SmoothedMABidAskVmf 			= sc.Subgraph[0]; //Output as DRAWSTYLE_BAR (histogram) - Smoothed MA of the Vmf with an additional EMA
	SCSubgraphRef MABidAskVmf 					= sc.Subgraph[1]; //EMA of the Vmf, used for background calculations
	//SCSubgraphRef LastMinusOpenRange 			= sc.Subgraph[2]; //Last minus Open range, used for background calculations
	//SCSubgraphRef ABSLastMinusOpenRange		= sc.Subgraph[3]; //Absolute value of the Last minus Open range, used for background calculations
	//SCSubgraphRef MAABSLastMinusOpenRange 	= sc.Subgraph[4]; //Moving average of the absolute value of the Last minus Open range, used for background calculations
	//SCSubgraphRef LastMinusOpenRangeAsPercOfMA= sc.Subgraph[5]; //Last - Open Range as percent of the moving average, used for background calculations
	SCSubgraphRef TRPerc 						= sc.Subgraph[2]; //True Range percent, used for background calculations
	SCSubgraphRef ABSTRPerc 					= sc.Subgraph[3]; //Absolute value of the True Range percent, used for background calculations
	SCSubgraphRef MAABSTRPerc 					= sc.Subgraph[4]; //Moving average of the True Range percent, used for background calculations
	SCSubgraphRef TRPercAsPercOfMA 				= sc.Subgraph[5]; //True Range Percent as a percent of the moving average, used for background calculations
	SCSubgraphRef CumulativeDelta 				= sc.Subgraph[6]; //AskVolume - BidVolume (cumulative delta), used for background calculations
	SCSubgraphRef ABSCumulativeDelta 			= sc.Subgraph[7]; //Absolute value of AskVolume - BidVolume (cumulative delta), used for background calculations
	SCSubgraphRef MAABSCumulativeDelta 			= sc.Subgraph[8]; //Moving average of the absolute value of AskVolume - BidVolume (cumulative delta), used for background calculations
	SCSubgraphRef CumulativeDeltaAsPercOfMA		= sc.Subgraph[9]; //Volume as a percent of the moving average of the volume, used for background calculations
	SCSubgraphRef BidAskVmf 					= sc.Subgraph[10]; //TRPercAsPercOfMA +  VolAsPercOfMA, used for background calculations
	
	//Inputs
	SCInputRef ShortMADuration      = sc.Input[0];
	SCInputRef MediumMADuration     = sc.Input[1];
	SCInputRef LongMADuration      	= sc.Input[2];
	SCInputRef MAType            	= sc.Input[3];
	SCInputRef MA2Type            	= sc.Input[4];
	SCInputRef VolFactor			= sc.Input[5];
	
	//SCSubgraphRef AskVolume = sc.Subgraph[0];
	//SCSubgraphRef BidVolume = sc.Subgraph[1];
	//SCSubgraphRef ZeroLine = sc.Subgraph[3];
	//SCSubgraphRef Difference = sc.Subgraph[4];

	//SCInputRef InvertStudy = sc.Input[3];
	//SCInputRef ShowBidVolumePositive = sc.Input[4];
	//SCInputRef TryUseNonzeroVolumes = sc.Input[5];

	if (sc.SetDefaults)
	{
		sc.GraphName = "LEW Bid/Ask VMF";
		
		// During development set this flag to 1, so the DLL can be rebuilt without restarting Sierra Chart. When development is completed, set it to 0 to improve performance.
		sc.FreeDLL = 1;

		sc.AutoLoop = 1;  //Automatic looping is enabled. 
		
		//Output Subgraph
		SmoothedMABidAskVmf.Name = "LEW Bid/Ask VMF";
		SmoothedMABidAskVmf.DrawStyle = DRAWSTYLE_BAR;
		SmoothedMABidAskVmf.PrimaryColor = RGB (0, 255, 0);
		SmoothedMABidAskVmf.SecondaryColor = RGB (255, 0, 0);
		
		//Input
		ShortMADuration.Name = "Short Moving Average Duration";
		ShortMADuration.SetInt(5);
		ShortMADuration.SetIntLimits(1,10);
		
		//Input
		MediumMADuration.Name = "Medium Moving Average Duration";
		MediumMADuration.SetInt(10);
		MediumMADuration.SetIntLimits(1,100);
		
		//Input
		LongMADuration.Name = "Long Moving Average Duration";
		LongMADuration.SetInt(126);
		LongMADuration.SetIntLimits(1,1000);
		
		//Input
		MAType.Name = "Moving Average Type";
		MAType.SetMovAvgType(MOVAVGTYPE_EXPONENTIAL);
		
		//Input
		MA2Type.Name = "Moving Average 2 Type";
		MA2Type.SetMovAvgType(MOVAVGTYPE_EXPONENTIAL);
		
		//Input
		VolFactor.Name = "Volume Factor";
		VolFactor.SetFloat(1.0f);
		VolFactor.SetFloatLimits(0.1, 10.0);
		
		/*
		sc.GraphName = "BidVolume vs. AskVolume";
		sc.ValueFormat= 0;

		AskVolume.Name = "Ask Volume";
		AskVolume.PrimaryColor = RGB(0, 255, 0);
		AskVolume.DrawStyle = DRAWSTYLE_BAR;
		AskVolume.DrawZeros = true;

		BidVolume.Name = "Bid Volume";
		BidVolume.PrimaryColor = RGB(255, 0, 0);
		BidVolume.DrawStyle = DRAWSTYLE_BAR;
		BidVolume.DrawZeros = true;

		ZeroLine.Name = "Zero Line";
		ZeroLine.PrimaryColor = RGB(255,127,0);
		ZeroLine.DrawStyle = DRAWSTYLE_LINE;
		ZeroLine.DrawZeros = true;

		Difference.Name = "Difference";
		Difference.PrimaryColor = RGB(255, 255, 0);
		Difference.DrawStyle = DRAWSTYLE_LINE;
		Difference.DrawZeros = true;

		InvertStudy.Name = "Invert Study";
		InvertStudy.SetYesNo(0);

		ShowBidVolumePositive.Name = "Show Bid Volume As Positive";
		ShowBidVolumePositive.SetYesNo(0);

		TryUseNonzeroVolumes.Name = "Try Use Non-Zero Bid/Ask Volumes for Difference";
		TryUseNonzeroVolumes.SetYesNo(0);
		*/
		
		return;
	}

	// Section 2 - Do data processing here
	
	//Set the starting index based on the number of bars needed for the long MA
	sc.DataStartIndex = LongMADuration.GetInt() - 1;
	int Index = sc.Index;
	/*
	// Calculate the True Range (Last - Prev Last) as perc of the EMA of the True Range
	LastMinusOpenRange[Index] = (sc.BaseDataIn[SC_LAST][Index] - sc.BaseDataIn[SC_LAST][Index-1]);
	if (LastMinusOpenRange[Index] < 0)
		ABSLastMinusOpenRange[Index] = -1 * LastMinusOpenRange[Index];
	else
		ABSLastMinusOpenRange[Index] = LastMinusOpenRange[Index];
	sc.MovingAverage(ABSLastMinusOpenRange, MAABSLastMinusOpenRange, MAType.GetMovAvgType(), LongMADuration.GetInt());
	LastMinusOpenRangeAsPercOfMA[Index] = LastMinusOpenRange[Index] / MAABSLastMinusOpenRange[Index];
	*/
	
	//Calculate the True Range (as Last - Open) as a perc of the True Range Perc EMA	
	TRPerc[Index] = (sc.BaseDataIn[SC_LAST][Index] - sc.BaseDataIn[SC_OPEN][Index]) / sc.BaseDataIn[SC_LAST][Index];
	if (TRPerc[Index] < 0)
		ABSTRPerc[Index] = -1 * TRPerc[Index];
	else
		ABSTRPerc[Index] = TRPerc[Index];
	//True Range Perc EMA
	sc.MovingAverage(ABSTRPerc, MAABSTRPerc, MAType.GetMovAvgType(), LongMADuration.GetInt());
	//True Range as perc of the True Range Perc EMA
	TRPercAsPercOfMA[Index] = TRPerc[Index] / MAABSTRPerc[Index];
		
	// Calculate the Cumulative Delta as a perc of the MA of the cumulative delta.
	// Perc should be positive for positive cumulative delta, negative for negative cum delta.
	CumulativeDelta[Index] = sc.AskVolume[Index] - sc.BidVolume[Index];
	if (CumulativeDelta[Index] < 0)
		ABSCumulativeDelta[Index] = -1 * CumulativeDelta[Index];
	else
		ABSCumulativeDelta[Index] = CumulativeDelta[Index];
	sc.MovingAverage(ABSCumulativeDelta, MAABSCumulativeDelta, MAType.GetMovAvgType(), LongMADuration.GetInt());
	CumulativeDeltaAsPercOfMA[Index] = CumulativeDelta[Index] / MAABSCumulativeDelta[Index];
	
	//Calulate the BidAskVMF as sum of the Last - Open range as Perc of MA + Cumulative Delta as perc of MA (Cumulative Delt uses VolFactor to add to weight)
	BidAskVmf[Index] = TRPercAsPercOfMA[Index] + (CumulativeDeltaAsPercOfMA[Index] * VolFactor.GetFloat());
	sc.MovingAverage(BidAskVmf, MABidAskVmf, MA2Type.GetMovAvgType(), MediumMADuration.GetInt());
	sc.MovingAverage(MABidAskVmf, SmoothedMABidAskVmf, MA2Type.GetMovAvgType(), ShortMADuration.GetInt());
	
	
	/*
	int Invert = 1;
	if(InvertStudy.GetYesNo() == 1)
		Invert = -1;


	// Check for the appropriate chart type
	if (sc.ChartDataType != INTRADAY_DATA)
	{
		if (sc.Index == 0)
		{
			sc.AddMessageToLog("This study can only be applied to an Intraday Chart", 1);
		}
		return;
	}

	int StartIndex = sc.UpdateStartIndex;


	
		// Loop through the new indexes to fill in
		for (int DestIndex = StartIndex; DestIndex < sc.ArraySize; ++DestIndex)
		{
			float BidVolumeVal = sc.BidVolume[DestIndex];
			float AskVolumeVal = sc.AskVolume[DestIndex];

			AskVolume[DestIndex] = AskVolumeVal * Invert;

			if (ShowBidVolumePositive.GetYesNo() == 1)
				BidVolume[DestIndex] = BidVolumeVal * Invert;
			else
				BidVolume[DestIndex] = - BidVolumeVal * Invert;

			ZeroLine[DestIndex] = 0;

			if(TryUseNonzeroVolumes.GetYesNo() == 1)
			{
				// if both volume are zero skip this iteration
				if(BidVolumeVal == 0 && AskVolumeVal == 0)
					continue;

				// if Bid Volume is zero try to find nonzero volume in previous elements
				if(BidVolumeVal == 0)
				{
					int Index = DestIndex - 1;
					while(Index >= 0 && BidVolumeVal == 0)
					{
						BidVolumeVal = sc.BidVolume[Index];
						Index--;
					}
				}

				// if Ask Volume is zero try to find nonzero volume in previous elements
				if(AskVolumeVal == 0)
				{
					int Index = DestIndex - 1;
					while(Index >= 0 && AskVolumeVal == 0)
					{
						AskVolumeVal = sc.AskVolume[Index];
						Index--;
					}
				}
			}
			Difference[DestIndex] = AskVolumeVal - BidVolumeVal;
		}
	*/
}

/*==========================================================================*/

// Sierra Chart Inertia 2 indicator modified per my requirements
SCSFExport scsf_LEWInertia(SCStudyInterfaceRef sc)
{
	// Section 1 - Set the configuration variables and defaults
	
	//Output Subgraphs and Subgraphs used for calculations to produce the output Subgraphs	
	SCSubgraphRef Inertia = sc.Subgraph[0]; // Output as DRAWSTYLE_BAR (histogram) - the LEW Inertia Indicator
	SCSubgraphRef RVI = sc.Subgraph[1]; // Used for background processing

	//Inputs
	SCInputRef StdDeviationLength = sc.Input[0];
	SCInputRef RviLength = sc.Input[1];
	SCInputRef LinearRegressionLength = sc.Input[2];
	
	if (sc.SetDefaults)
	{
		sc.GraphName = "LEW Inertia";

		sc.AutoLoop = 1;
		sc.GraphRegion = 3;
		sc.FreeDLL = 1; 

		//Output subgraph
		Inertia.Name = "LEW Inertia";
		Inertia.DrawStyle = DRAWSTYLE_BAR;
		Inertia.PrimaryColor = RGB (0, 255, 0);
		Inertia.SecondaryColor = RGB (255, 0, 0);
		Inertia.DrawZeros = true;
		Inertia.LineWidth = 1;

		//Input
		StdDeviationLength.Name = "Standard Deviation Length";
		StdDeviationLength.SetInt(9);

		//Input
		RviLength.Name = "Relative Volatility Index Length";
		RviLength.SetInt(14);

		//Input
		LinearRegressionLength.Name = "Linear Regression Length";
		LinearRegressionLength.SetInt(10);

		return;
	}

	// Section 2 - Do data processing here
	
	sc.DataStartIndex = max(StdDeviationLength.GetInt(), max(RviLength.GetInt(), LinearRegressionLength.GetInt()));
	if (sc.Index < sc.DataStartIndex)
		return;

	int Index = sc.Index;
	
	//Calculate RVI
	SCFloatArrayRef RviUp = RVI.Arrays[0];
	SCFloatArrayRef RviDown = RVI.Arrays[1];
	SCFloatArrayRef RviUpAvg = RVI.Arrays[2];
	SCFloatArrayRef RviDownAvg = RVI.Arrays[3];
	SCFloatArrayRef StdDeviation = RVI.Arrays[4];

	sc.StdDeviation(sc.Close, StdDeviation, StdDeviationLength.GetInt());

	if (sc.Close[Index] > sc.Close[Index - 1])
	{
		RviUp[Index] = StdDeviation[Index];
		RviDown[Index] = 0.0f;
	}
	else
	{
		RviUp[Index] = 0.0f;
		RviDown[Index] = StdDeviation[Index];
	}

	if (RviLength.GetInt() !=0)
	{
		RviUpAvg[Index] = (RviUpAvg[Index - 1] * (RviLength.GetInt() - 1) +  RviUp[sc.Index]) / RviLength.GetInt();
		RviDownAvg[Index] = (RviDownAvg[Index - 1] * (RviLength.GetInt() - 1) +  RviDown[Index]) / RviLength.GetInt();
	}
	else
	{
		RviUpAvg[Index] = 0.0f;
		RviDownAvg[Index] = 0.0f;
	}

	if (RviUpAvg[Index] + RviDownAvg[Index] != 0.0f)
		RVI[Index] = (RviUpAvg[Index] / (RviUpAvg[Index] + RviDownAvg[Index])) * 100;
	else
		RVI[Index] = 0.0f;

	// Calculate Inertia
	sc.LinearRegressionIndicator(RVI, Inertia, LinearRegressionLength.GetInt());
	Inertia[Index] -= 50;
}


// LEW Volatility Target
SCSFExport scsf_LEWVolatilityTarget(SCStudyInterfaceRef sc)
{
	// Section 1 - Set the configuration variables and defaults
	
	//Output Subgraphs and Subgraphs used for calculations to produce the output Subgraphs	
	SCSubgraphRef MABarRangePlusStdDevsAsPercOfClose = sc.Subgraph[0]; // Output as DRAWSTYLE_BAR (histogram) - the LEW Volatility Target Indicator - Moving Average of H-L plus two Std Devs as percent of close
	SCSubgraphRef BarRange = sc.Subgraph[1]; // Bar Range (H-L), used for background calc
	SCSubgraphRef MABarRange = sc.Subgraph[2]; // Moving Average of H-L, used for background calc
	SCSubgraphRef StdDevBarRange = sc.Subgraph[3]; // Standarcd Deviation of H-L, used for background calc
	SCSubgraphRef MABarRangePlusStdDevs = sc.Subgraph[4]; // Moving Average of H-L plus two Std Devs, used for background calc
	SCSubgraphRef TargetInPoints = sc.Subgraph[5]; // Output as info only, sub graph will be hidden, represents the point target based on the MA of the range plus the defined number of Std Devs
	SCSubgraphRef UpPriceTarget = sc.Subgraph[6]; // Output as info only, sub graph will be hidden, represents the up price target
	SCSubgraphRef DownPriceTarget = sc.Subgraph[7]; // Output as info only, sub graph will be hidden, represents the down price target
	SCSubgraphRef NextBarOpen = sc.Subgraph[8]; // Output as info only, sub graph will be hidden, represents the next bar's open
	SCSubgraphRef UpPriceTargetHit = sc.Subgraph[9]; // Output as info only, sub graph will be hidden, boolean representing whether the UP price target was hit
	SCSubgraphRef DownPriceTargetHit = sc.Subgraph[10]; // Output as info only, sub graph will be hidden, boolean representing whether the DOWN price target was hit
	SCSubgraphRef ActualTradeDuration = sc.Subgraph[11]; // Output as info only, subgraph will be hidden, represents the actual trade duration until UP or DOWN target was hit
	
	//Inputs
	SCInputRef MALength = sc.Input[0];
	SCInputRef StdDevLength = sc.Input[1];
	SCInputRef NumberOfStdDevs = sc.Input[2];
	SCInputRef TradeDurationLength = sc.Input[3];
		
	if (sc.SetDefaults)
	{
		sc.GraphName = "LEW Volatility Target";

		sc.AutoLoop = 1;
		sc.GraphRegion = 1;
		sc.FreeDLL = 1; 

		//Output subgraphs
		MABarRangePlusStdDevsAsPercOfClose.Name = "LEW Volatility Target";
		MABarRangePlusStdDevsAsPercOfClose.DrawStyle = DRAWSTYLE_BAR;
		MABarRangePlusStdDevsAsPercOfClose.PrimaryColor = RGB (2550, 255, 255);
		MABarRangePlusStdDevsAsPercOfClose.DrawZeros = true;
		MABarRangePlusStdDevsAsPercOfClose.LineWidth = 1;
		
		TargetInPoints.Name = "Points Target";
		TargetInPoints.DrawStyle = DRAWSTYLE_IGNORE;
		TargetInPoints.PrimaryColor = RGB (255, 255, 255);
		
		UpPriceTarget.Name = "UP Price Target";
		UpPriceTarget.DrawStyle = DRAWSTYLE_IGNORE;
		UpPriceTarget.PrimaryColor = RGB (255, 255, 255);
		
		DownPriceTarget.Name = "DOWN Price Target";
		DownPriceTarget.DrawStyle = DRAWSTYLE_IGNORE;
		DownPriceTarget.PrimaryColor = RGB (255, 255, 255);
		
		NextBarOpen.Name = "Next Bar Open";
		NextBarOpen.DrawStyle = DRAWSTYLE_IGNORE;
		NextBarOpen.PrimaryColor = RGB (255, 255, 255);
		
		UpPriceTargetHit.Name = "UP Price Target Hit";
		UpPriceTargetHit.DrawStyle = DRAWSTYLE_IGNORE;
		UpPriceTargetHit.PrimaryColor = RGB (255, 255, 255);
		
		DownPriceTargetHit.Name = "Down Price Target Hit";
		DownPriceTargetHit.DrawStyle = DRAWSTYLE_IGNORE;
		DownPriceTargetHit.PrimaryColor = RGB (255, 255, 255);
		
		ActualTradeDuration.Name = "Actual Trade Duration";
		ActualTradeDuration.DrawStyle = DRAWSTYLE_IGNORE;
		ActualTradeDuration.PrimaryColor = RGB (255, 255, 255);

		//Inputs
		StdDevLength.Name = "Standard Deviation Length";
		StdDevLength.SetInt(50);

		MALength.Name = "Moving Average Length";
		MALength.SetInt(50);
		
		NumberOfStdDevs.Name = "Number of Std Devs for Target";
		NumberOfStdDevs.SetInt(3);
		
		TradeDurationLength.Name = "Trade Duration Length";
		TradeDurationLength.SetInt(50);

		return;
	}

	// Section 2 - Do data processing here
	
	sc.DataStartIndex = max(StdDevLength.GetInt(), MALength.GetInt());
	if (sc.Index < sc.DataStartIndex)
		return;

	int Index = sc.Index;
	
	// Calculate the points target based on the MA of the bar range (H-L) plus a certain number of Std Devs
	BarRange[Index] = sc.High[Index] - sc.Low[Index];
	sc.MovingAverage(BarRange, MABarRange, MOVAVGTYPE_SIMPLE, MALength.GetInt());
	sc.StdDeviation(BarRange, StdDevBarRange, StdDevLength.GetInt());
	MABarRangePlusStdDevs[Index] = MABarRange[Index] + (NumberOfStdDevs.GetInt() * StdDevBarRange[Index]);
	MABarRangePlusStdDevsAsPercOfClose[Index] = (MABarRangePlusStdDevs[Index]/sc.Close[Index]) * 100;
	TargetInPoints[Index] = (float)sc.RoundToTickSize(((MABarRangePlusStdDevsAsPercOfClose[Index]/100) * sc.Close[Index]), sc.TickSize);
	if (sc.ArraySize - sc.Index > 1) //If ArraySize - Index == 1 then it is last bar and we can not reference array index of Index+1 because it wouldn't exist and would crash the system
	{
		UpPriceTarget[Index] = sc.Open[Index + 1] + TargetInPoints[Index]; //Use currenr bar's TargetInPoints but next bar's open because the trade will begin at next bar's open
		DownPriceTarget[Index] = sc.Open[Index + 1] - TargetInPoints[Index]; //Use currenr bar's TargetInPoints but next bar's open because the trade will begin at next bar's open
		NextBarOpen[Index] = sc.Open[Index + 1]; // For display only
	}
	
	// Determine if UP or DOWN target is hit within the defined trade duration or the duration to the last bar...whichever is less.
	// NOTE: Need to be careful in below code not to reference an index parameter that is greater than sc.ArraySize as this will crash the system...
	// in other words reference a future bar that doesn't exist yet. The compiler won't catch this type of error becuase sc.ArraySize is not known until runtime.
	
	int TradeDuration = TradeDurationLength.GetInt();
	
	if (sc.ArraySize - sc.Index < TradeDuration)
		TradeDuration = sc.ArraySize - sc.Index - 1; //If there are 5 bars left in chart, i.e. ArraySize=100 and Index=95, and we start checking for targets beginning at the
													 //next bar (Index+1=96), and we can't reference an array index > 99, then the trade duration should only be 4 bars
	
	for (int i = 1; i <= TradeDuration; i++)
	{
		if (sc.High[Index + i] > UpPriceTarget[Index])
		{	
			UpPriceTargetHit[Index] = true;
			ActualTradeDuration[Index] = i;
			break;
		}
		
		if (sc.Low[Index + i] < DownPriceTarget[Index])
		{
			DownPriceTargetHit[Index] = true;
			ActualTradeDuration[Index] = i;
			break;
		}
	}
	
}

/*==========================================================================*/
SCSFExport scsf_LEWUpTickVolume(SCStudyInterfaceRef sc)
{
	SCSubgraphRef UpTickVol = sc.Subgraph[0];

	if (sc.SetDefaults)
	{
		sc.GraphName = "UpTick Volume";

		sc.ValueFormat = 0;
		sc.AutoLoop = 1;
		sc.MaintainAdditionalChartDataArrays = 1;

		UpTickVol.Name = "UpTick Volume";
		UpTickVol.DrawStyle = DRAWSTYLE_BAR;
		UpTickVol.PrimaryColor = RGB(0,255,0);
		UpTickVol.DrawZeros = true;

		return;
	}

	UpTickVol[sc.Index] = sc.UpTickVolume[sc.Index];
}

/*==========================================================================*/

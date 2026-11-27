//! Inventory "Use" on a GPS tracker item opens the plant / sweep choice.
modded class ROOT_AER_InventoryUse
{
	//------------------------------------------------------------------------------------------------
	override static bool Handles(IEntity item)
	{
		if (ROOT_RCW_TrackerItemComponent.Of(item))
			return true;

		return super.Handles(item);
	}

	//------------------------------------------------------------------------------------------------
	override static void Use(IEntity item)
	{
		if (ROOT_RCW_TrackerItemComponent.Of(item))
		{
			ROOT_RCW_GmClient.OpenTracker();
			return;
		}

		super.Use(item);
	}
}

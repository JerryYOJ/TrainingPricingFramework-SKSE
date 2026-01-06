class TrainingPrice {
public:
	static void Install();
protected:
	static float GetCost(unsigned int a_av);
private:

	inline static REL::Relocation<decltype(GetCost)> _GetCost;
};
#include "json.hpp"

#include <boost/algorithm/string.hpp>

class ConfigManager : public SINGLETON<ConfigManager> {
public:
	void ReadRules() {
		const std::filesystem::path dir = "Data/SKSE/Plugins/TrainingPricing";
		if (!std::filesystem::exists(dir)) return;
		for (auto&& file : std::filesystem::directory_iterator(dir)) {
			std::ifstream ifile(file.path());
			if (!ifile.good()) continue;
			try {
				auto&& data = nlohmann::json::parse(ifile);
				if (data.is_discarded()) continue;
				Parse(data);
			}
			catch (...) {
			}
		}
	}

	float Check(RE::Actor* trainerRef) {
		auto&& player = RE::PlayerCharacter::GetSingleton();
		auto&& trainer = trainerRef->GetActorBase();
		float res = 1.0f;
		
		auto&& rel = RE::BGSRelationship::GetRelationship(player->GetActorBase(), trainer);
		auto&& race = trainer->race;

		for (auto&& r : rules) {
			if (r.trainer && trainer != r.trainer) continue;
			if (rel && !r.acquaintance.check(rel->level.underlying())) continue;
			if (!r.trainerKeywords.empty()) 
				if(!trainer->HasKeywordInArray(r.trainerKeywords, true)) 
					if(race == nullptr || !race->HasKeywordInArray(r.trainerKeywords, true)) continue;
			if (r.perk && !player->HasPerk(r.perk)) continue;
			if (!r.locations.empty() && !isPlayerinAnyLoc(r.locations)) continue;
			if (!r.trainerFactions.empty() && !isActorinAllFac(trainerRef, r.trainerFactions)) continue;
			if (!r.playerFactions.empty() && !isActorinAllFac(player, r.playerFactions)) continue;
			if (!r.quest.check()) continue;
			if (!r.global.check()) continue;
			if (r.conditionPerk && !r.conditionPerk->perkConditions.IsTrue(player, trainerRef)) continue;
			
			res *= r.trainMult;
		}


		return res;
	}
private:
	bool isActorinAllFac(RE::Actor* act, std::vector<RE::TESFaction*>& facs) {
		for (auto&& fac : facs) {
			if (!act->IsInFaction(fac)) return false;
		}
		return true;
	}
	bool isPlayerinAnyLoc(std::vector<RE::BGSLocation*>& locs) {
		const auto&& player = RE::PlayerCharacter::GetSingleton();

		for (auto&& loc : locs) {
			auto&& current = player->GetCurrentLocation();
			while (current) {
				if (current == loc) return true;
				current = current->parentLoc;
			}
		}
		return false;
	}


	void Parse(nlohmann::json_abi_v3_12_0::json& data) {
		rules.reserve(data.size());

		for (auto&& it : data) {
			Rule newRule{};

			if (it.contains("trainMult")) {
				newRule.trainMult = it.at("trainMult").get<float>();
			}
			else {
				logger::warn("No multipler??", it.dump());
				continue;
			}
			if (it.contains("trainer")) {
				const auto& id = it.at("trainer");
				newRule.trainer = RE::TESForm::LookupByEditorID<RE::TESNPC>(id);

				if (newRule.trainer == nullptr) {
					logger::warn("trainer not found! {}", id.dump());
					continue;
				}

			}
			if (it.contains("acquaintance")) {
				const auto& r = it.at("acquaintance");

				if (r.contains("value")) {
					try {
						newRule.acquaintance.number = r.at("value").get<int>();
						if (r.contains("comparison")) {
							newRule.acquaintance.op = r.at("comparison").get<std::string>();
						}
					}
					catch (std::exception& e) {
						logger::warn("Error proccessing rule {} {}", r.dump(), e.what());
						continue;
					}
				}
			}
			if (it.contains("trainerKeywords")) {
				const auto& r = it.at("trainerKeywords");

				try {
					for (auto&& key : r) {
						auto&& tmp = RE::TESForm::LookupByEditorID<RE::BGSKeyword>(key);

						if (tmp == nullptr) throw std::exception(std::format("cant find keyword! {}", key.dump()).c_str());

						newRule.trainerKeywords.push_back(tmp);
					}
				}
				catch (std::exception& e) {
					logger::warn("Error proccessing rule {} {}", r.dump(), e.what());
					continue;
				}
			}
			if (it.contains("perk")) {
				const auto& id = it.at("perk");
				newRule.perk = RE::TESForm::LookupByEditorID<RE::BGSPerk>(id);

				if (newRule.perk == nullptr) {
					logger::warn("perk not found {}", id.dump());
				}
			}
			if (it.contains("locations")) {
				const auto& r = it.at("locations");

				try {
					for (auto&& loc : r) {
						auto&& tmp = RE::TESForm::LookupByEditorID<RE::BGSLocation>(loc);

						if (tmp == nullptr) throw std::exception(std::format("Cant find location! {}", loc.dump()).c_str());

						newRule.locations.push_back(tmp);
					}
				}
				catch (std::exception& e) {
					logger::warn("Error proccessing rule {} {}", r.dump(), e.what());
					continue;
				}

			}
			if (it.contains("trainerFactions")) {
				const auto& r = it.at("trainerFactions");

				try {
					for (auto&& fac : r) {
						auto&& tmp = RE::TESForm::LookupByEditorID<RE::TESFaction>(fac);

						if (tmp == nullptr) throw std::exception(std::format("faction not found! {}", fac.dump()).c_str());

						newRule.trainerFactions.push_back(tmp);
					}
				}
				catch (std::exception& e) {
					logger::warn("Error proccessing rule {} {}", r.dump(), e.what());
					continue;
				}
			}
			if (it.contains("playerFactions")) {
				const auto& r = it.at("playerFactions");

				try {
					for (auto&& fac : r) {
						auto&& tmp = RE::TESForm::LookupByEditorID<RE::TESFaction>(fac);

						if (tmp == nullptr) throw std::exception(std::format("faction not found! {}", fac.dump()).c_str());

						newRule.playerFactions.push_back(tmp);
					}
				}
				catch (std::exception& e) {
					logger::warn("Error proccessing rule {} {}", r.dump(), e.what());
					continue;
				}

			}
			if (it.contains("global")) {
				const auto& r = it.at("global");

				if (r.contains("name")) {

					try {
						newRule.global.form = RE::TESForm::LookupByEditorID<RE::TESGlobal>(r["name"]);
						if (r.contains("value")) newRule.global.rule.number = r["value"].get<float>();
						if (r.contains("comparison")) newRule.global.rule.op = r["comparison"].get<std::string>();

						if (newRule.global.form == nullptr) throw std::exception(std::format("global not found! {}", r["name"].dump()).c_str());
					}
					catch (std::exception& e) {
						logger::warn("Error proccessing rule {} {}", r.dump(), e.what());
						continue;
					}
				}
				else {
					logger::warn("Detected global rule but no name???");
				}
			}
			if (it.contains("quest")) {
				const auto& r = it.at("quest");

				if (r.contains("id")) {

					try {
						auto&& quest = RE::TESForm::LookupByEditorID<RE::TESQuest>(r["id"]);
						if (quest) {
							newRule.quest.form = quest;
							if (r.contains("stage")) newRule.quest.rule.number = r["stage"].get<uint16_t>();
							if (r.contains("comparison")) newRule.quest.rule.op = r["comparison"].get<std::string>();
						}
						else {
							logger::warn("quest not found {}", r["id"]);
							continue;
						}
					}
					catch (std::exception& e) {
						logger::warn("Error proccessing rule {} {}", r.dump(), e.what());
						continue;
					}
				}
				else {
					logger::warn("Found quest rule but no id???");
					continue;
				}
			}
			if (it.contains("conditionPerk")) {
				const auto& id = it.at("conditionPerk");
				newRule.conditionPerk = RE::TESForm::LookupByEditorID<RE::BGSPerk>(id);

				if (newRule.conditionPerk == nullptr) {
					logger::warn("Perk not found! {}", id.dump());
					continue;
				}
			}
			

			rules.push_back(newRule);
		}

		return;
	}

	template<Numeric T>
	struct numberRule {
		T number;
		std::string op;

		numberRule(T num, std::string comp) : number(num), op(comp) {};

		bool check(T other) {
			if (op == "=" || op == "==") return number == other;
			if (op == "<") return number < other;
			if (op == "<=") return number <= other;
			if (op == ">") return number > other;
			if (op == ">=") return number >= other;
			if (op == "!=") return number != other;
			return false;
		}
	};

	struct QuestRule {
		RE::TESQuest* form = nullptr;
		numberRule<uint16_t> rule{0, ">="};

		bool check() {
			if (form == nullptr) return true;

			return rule.check(form->currentStage);
		}
	};

	struct GlobalVarRule {
		RE::TESGlobal* form = nullptr;
		numberRule<float> rule{ 1.0f, "=" };

		bool check() {
			if (form == nullptr) return true;

			return rule.check(form->value);
		}
	};

	struct Rule {
		RE::TESNPC* trainer = nullptr;
		numberRule<int> acquaintance{ 8, "<=" };
		std::vector<RE::BGSKeyword*> trainerKeywords{};
		RE::BGSPerk* perk = nullptr;
		std::vector<RE::BGSLocation*> locations{};
		std::vector<RE::TESFaction*> playerFactions{};
		std::vector<RE::TESFaction*> trainerFactions{};
		GlobalVarRule global{};
		QuestRule quest{};
		RE::BGSPerk* conditionPerk = nullptr;
		float trainMult = 1.0f;
	};

	std::vector<Rule> rules;
};
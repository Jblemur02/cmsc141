#include "ab/Game.h"

// How a mount is won: the first meeting, the hand held out, and what happens to the animal that was out before.
namespace ab
{
/** Sends the one that is out away on its own feet, so that only one ever stands beside her. */
void Game::SendOff()
{
	if (!steed.Out()) { return; }
	if (!meet.On()) { guest = steed; guest.marked = false; guest.Leave(); }
	steed.Reset();
}

void Game::Grant(Mount m)
{
	if (m >= Mount::Count) { return; }
	const MountDef& d = GetMount(m);
	const bool fresh = !prog.Has(m);
	prog.mounts |= 1u << static_cast<int>(m);
	prog.mount = m;
	if (meet.On() && meet.who == m && guest.Out())
	{
		// The one that stood here is the one that comes from now on. Whoever brought her here goes home.
		const Steed old = steed;
		steed = guest; steed.Wait(guest.pos, guest.yaw);
		if (old.Out() && old.state != Ride::Ridden) { guest = old; guest.marked = false; guest.Leave(); } else { guest.Reset(); }
		steps.push_back({Step::Rear, steed.pos, static_cast<float>(m)});
	}
	meet = Meeting();
	footing.Fresh();
	quests.Befriended(d.id);
	if (fresh)
	{
		events.push_back({Ev::Burst, (steed.Out() ? steed.pos : stride.pos) + Vec3(0.f, 0.f, 120.f), {}, 0, -1, 260.f, ""});
		Say(NoteKind::Title, std::string(d.name) + " will come when you whistle", HabitOf(m).gift);
		Say(NoteKind::Hint, d.name, d.text);
	}
	wantSave = true;
}

void Game::Introduce(Mount m, const Vec3& at, float facing)
{
	if (m >= Mount::Count || prog.Has(m)) { return; }
	meet = Meeting();
	meet.who = m; meet.at = at; meet.faces = facing; meet.free = true;
	guest.Reset();
	guest.who = m;
	guest.Wait(at, facing);
}

/** One animal at a time waits to be met: the nearest whose quest is not finished. */
void Game::Meetings(float dt)
{
	if ((meet.look -= dt) <= 0.f)
	{
		meet.look = 0.5f;
		if (!meet.On() && !guest.Out())
		{
			for (const QuestDef& d : quests.defs)
			{
				if (d.mount < 0 || d.mount >= kMounts || quests.Done(d.id) || prog.Has(static_cast<Mount>(d.mount)) || Dist(d.stands, stride.pos) > 9000.f) { continue; }
				const QuestStep* s = quests.Current(d.id);
				if (!d.early && !(s && s->goal == Goal::Befriend)) { continue; }
				Introduce(static_cast<Mount>(d.mount), d.stands, d.faces);
				meet.quest = d.id; meet.free = false;
				break;
			}
		}
		if (meet.On() && !meet.quest.empty())
		{
			const QuestDef* d = quests.Def(meet.quest);
			const QuestStep* s = quests.Current(meet.quest);
			if (!d || quests.Done(meet.quest) || Dist(meet.at, stride.pos) > 12000.f) { meet = Meeting(); guest.Reset(); return; }
			// Whoever finds the animal has found the story.
			if (!s && d->early && Dist2D(stride.pos, meet.at) < 3200.f && std::fabs(stride.pos.z - meet.at.z) < 900.f) { quests.Start(meet.quest); }
			// Its captors may have been dealt with before anybody asked.
			if (s && s->goal == Goal::Clear) { for (size_t i = 0; i < live.size(); ++i) { if (live[i].beaten && world->encounters[i].id == s->targets[0]) { quests.Cleared(s->targets[0]); break; } } }
			meet.free = s && s->goal == Goal::Befriend;
		}
	}
	if (!meet.On() || !guest.Out()) { return; }
	const float d = Dist2D(guest.pos, stride.pos), pace = Len2D(stride.vel);
	const bool loud = Riding() || pace > 330.f || duel.InFight() || duel.hero.act == Act::Attack;
	meet.wait -= dt;
	if (!meet.free)
	{
		// Held fast, or bound to a place. It only shies.
		if (loud && d < 700.f && meet.wait <= 0.f) { meet.wait = 5.f; steps.push_back({Step::Shy, guest.pos, static_cast<float>(meet.who)}); }
		return;
	}
	if (guest.state != Ride::Waiting) { return; }
	if (loud && d < 760.f)
	{
		meet.trust = std::max(0.f, meet.trust - dt * 0.6f);
		if (meet.wait > 0.f) { return; }
		meet.wait = 1.4f;
		steps.push_back({Step::Shy, guest.pos, static_cast<float>(meet.who)});
		// It gives ground, but never far from where it was found.
		const Vec3 away = guest.pos + Norm(Flat(guest.pos - stride.pos), YawDir(guest.yaw)) * 260.f;
		if (Dist2D(away, meet.at) < 900.f && Clear(guest.pos, away)) { guest.Stroll(away, 240.f); }
		if (!meet.told) { meet.told = true; Say(NoteKind::Hint, std::string(GetMount(meet.who).name) + " shies", "Stand still, or go low. Let the animal come to you."); }
		return;
	}
	meet.trust = std::min(1.f, meet.trust + dt * (d < 1500.f ? 0.22f : 0.f));
	if (d < 1500.f && d > 235.f && pace < 290.f && meet.wait <= 0.f && meet.trust > 0.12f)
	{
		// A few steps, a look, a few steps more.
		const Vec3 to = guest.pos + Norm(Flat(stride.pos - guest.pos)) * std::min(330.f, d - 205.f);
		if (Clear(guest.pos, to)) { guest.Stroll(to, 135.f + 60.f * meet.trust); }
		meet.wait = 3.1f - 1.3f * meet.trust;
	}
}

bool Game::Clear(const Vec3& a, const Vec3& b) const
{
	const Vec3 up(0.f, 0.f, 110.f);
	const float z = probe->Ground(b + Vec3(0.f, 0.f, 120.f), 320.f);
	return z > -1e8f && std::fabs(z - a.z) < 130.f && probe->Free({b.x, b.y, z + 62.f}, 46.f, 130.f) && !probe->Ray(a + up, Vec3(b.x, b.y, z) + up).hit;
}

bool Game::MeetPrompt()
{
	if (!meet.On() || !meet.free || !guest.Out() || Riding() || Dist2D(guest.pos, stride.pos) > 285.f || std::fabs(guest.pos.z - stride.pos.z) > 150.f) { return false; }
	if (meet.trust < 0.5f) { return false; }
	prompt = {Verb::Greet, -1, std::string("Hold out a hand to ") + GetMount(meet.who).name};
	return true;
}
} // namespace ab

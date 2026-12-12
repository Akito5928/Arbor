#include "arbor/rendering/ContentBrowserContracts.h"

#include <cassert>

using namespace arbor::rendering;

int main() {
    ActiveContentBinding binding;
    assert(!binding.IsBound());
    assert(!binding.Bind(0, 10));
    assert(!binding.Bind(1, 0));

    assert(binding.Bind(7, 101));
    const auto first = binding.Current();
    assert(first.IsValid());
    assert(binding.Accepts(first));
    assert(!binding.Accepts(ContentBrowserBinding{8, 101, first.generation}));
    assert(!binding.Accepts(ContentBrowserBinding{7, 102, first.generation}));
    assert(!binding.Accepts(ContentBrowserBinding{7, 101, first.generation + 1}));

    assert(!binding.Unbind(102));
    assert(binding.IsBound());
    assert(binding.Unbind(101));
    assert(!binding.IsBound());
    assert(!binding.Accepts(first));

    assert(binding.Bind(8, 202));
    const auto second = binding.Current();
    assert(second.generation > first.generation);
    assert(!binding.Accepts(first));
    assert(binding.Accepts(second));

    assert((ContentBrowserEvent{second, ContentEventKind::AddressChanged, "https://example.com", 0}.IsValid()));
    assert((!ContentBrowserEvent{second, ContentEventKind::AddressChanged, "arbor-ui://app/index.html", 0}.IsValid()));
    assert(!ContentBrowserEvent{second, ContentEventKind::AddressChanged, "https://example.com\n", 0}.IsValid());
    assert((ContentBrowserEvent{second, ContentEventKind::TitleChanged, "Example", 0}.IsValid()));
    assert((!ContentBrowserEvent{{}, ContentEventKind::LoadingStarted, {}, 0}.IsValid()));
    return 0;
}

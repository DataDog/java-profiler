---
layout: default
title: musl-x64-hotspot-jdk11
---

## musl-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-14 11:33:27 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-x64 |
| JVM | hotspot |
| Java | jdk11 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 74 |
| CPU Cores (end) | 85 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 139 |
| Sample Rate | 2.32/sec |
| Health Score | 145% |
| Threads | 12 |
| Allocations | 68 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 17 |
| Sample Rate | 0.28/sec |
| Health Score | 18% |
| Threads | 6 |
| Allocations | 4 |

<details>
<summary>CPU Timeline (5 unique values: 74-87 cores)</summary>

```
1797265662 74
1797265667 74
1797265672 74
1797265677 74
1797265682 74
1797265687 74
1797265692 74
1797265697 74
1797265702 74
1797265707 74
1797265712 74
1797265717 76
1797265722 76
1797265727 78
1797265732 78
1797265737 78
1797265743 87
1797265748 87
1797265753 87
1797265758 87
```
</details>

---


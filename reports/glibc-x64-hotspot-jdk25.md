---
layout: default
title: glibc-x64-hotspot-jdk25
---

## glibc-x64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-10 08:40:16 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | hotspot |
| Java | jdk25 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 40 |
| CPU Cores (end) | 47 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 89 |
| Sample Rate | 1.48/sec |
| Health Score | 92% |
| Threads | 11 |
| Allocations | 52 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 13 |
| Sample Rate | 0.22/sec |
| Health Score | 14% |
| Threads | 9 |
| Allocations | 11 |

<details>
<summary>CPU Timeline (3 unique values: 40-48 cores)</summary>

```
1796909683 40
1796909688 40
1796909693 40
1796909698 48
1796909703 48
1796909708 48
1796909713 48
1796909718 48
1796909723 48
1796909728 48
1796909733 47
1796909738 47
1796909743 47
1796909748 47
1796909753 47
1796909758 47
1796909763 47
1796909768 47
1796909773 47
1796909778 47
```
</details>

---


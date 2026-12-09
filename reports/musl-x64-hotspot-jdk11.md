---
layout: default
title: musl-x64-hotspot-jdk11
---

## musl-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-09 10:49:41 EST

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
| CPU Cores (start) | 40 |
| CPU Cores (end) | 46 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 1507 |
| Sample Rate | 25.12/sec |
| Health Score | 1570% |
| Threads | 13 |
| Allocations | 739 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 1868 |
| Sample Rate | 31.13/sec |
| Health Score | 1946% |
| Threads | 17 |
| Allocations | 833 |

<details>
<summary>CPU Timeline (5 unique values: 40-57 cores)</summary>

```
1796831099 40
1796831104 40
1796831109 57
1796831114 57
1796831119 52
1796831124 52
1796831129 52
1796831134 52
1796831139 52
1796831144 52
1796831149 52
1796831154 52
1796831159 52
1796831164 52
1796831169 54
1796831174 54
1796831179 46
1796831184 46
1796831189 46
1796831194 46
```
</details>

---


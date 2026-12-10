---
layout: default
title: musl-x64-hotspot-jdk11
---

## musl-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-10 06:35:22 EST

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
| CPU Cores (start) | 56 |
| CPU Cores (end) | 54 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 131 |
| Sample Rate | 2.18/sec |
| Health Score | 136% |
| Threads | 11 |
| Allocations | 70 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 28 |
| Sample Rate | 0.47/sec |
| Health Score | 29% |
| Threads | 9 |
| Allocations | 3 |

<details>
<summary>CPU Timeline (2 unique values: 54-56 cores)</summary>

```
1796902140 56
1796902145 56
1796902150 56
1796902155 56
1796902160 56
1796902165 56
1796902170 56
1796902175 56
1796902180 56
1796902185 56
1796902190 56
1796902195 54
1796902200 54
1796902205 54
1796902210 54
1796902215 54
1796902220 54
1796902225 54
1796902230 54
1796902235 54
```
</details>

---


---
layout: default
title: glibc-arm64-hotspot-jdk11
---

## glibc-arm64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-09 13:19:45 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-arm64 |
| JVM | hotspot |
| Java | jdk11 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 30 |
| CPU Cores (end) | 30 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 100 |
| Sample Rate | 1.67/sec |
| Health Score | 104% |
| Threads | 8 |
| Allocations | 77 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 33 |
| Sample Rate | 0.55/sec |
| Health Score | 34% |
| Threads | 9 |
| Allocations | 16 |

<details>
<summary>CPU Timeline (1 unique values: 30-30 cores)</summary>

```
1796840149 30
1796840154 30
1796840159 30
1796840164 30
1796840169 30
1796840174 30
1796840179 30
1796840184 30
1796840189 30
1796840194 30
1796840199 30
1796840204 30
1796840209 30
1796840214 30
1796840219 30
1796840224 30
1796840229 30
1796840234 30
1796840239 30
1796840244 30
```
</details>

---


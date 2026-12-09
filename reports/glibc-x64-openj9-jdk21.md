---
layout: default
title: glibc-x64-openj9-jdk21
---

## glibc-x64-openj9-jdk21 - ✅ PASS

**Date:** 2026-12-09 10:49:40 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | openj9 |
| Java | jdk21 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 30 |
| CPU Cores (end) | 32 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 288 |
| Sample Rate | 4.80/sec |
| Health Score | 300% |
| Threads | 14 |
| Allocations | 0.0 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 286 |
| Sample Rate | 4.77/sec |
| Health Score | 298% |
| Threads | 16 |
| Allocations | 0.0 |

<details>
<summary>CPU Timeline (2 unique values: 30-32 cores)</summary>

```
1796831154 30
1796831159 30
1796831164 32
1796831169 32
1796831174 32
1796831179 32
1796831184 32
1796831189 32
1796831194 32
1796831199 32
1796831204 32
1796831209 32
1796831214 32
1796831219 32
1796831224 32
1796831229 32
1796831234 32
1796831239 32
1796831244 32
1796831249 32
```
</details>

---


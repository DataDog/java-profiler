---
layout: default
title: glibc-x64-hotspot-jdk21
---

## glibc-x64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-22 11:38:39 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | hotspot |
| Java | jdk21 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 65 |
| CPU Cores (end) | 59 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 112 |
| Sample Rate | 1.87/sec |
| Health Score | 117% |
| Threads | 8 |
| Allocations | 78 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 18 |
| Sample Rate | 0.30/sec |
| Health Score | 19% |
| Threads | 10 |
| Allocations | 14 |

<details>
<summary>CPU Timeline (5 unique values: 59-70 cores)</summary>

```
1797957162 65
1797957167 65
1797957172 65
1797957177 65
1797957182 65
1797957187 65
1797957192 65
1797957197 65
1797957202 67
1797957207 67
1797957212 67
1797957217 67
1797957222 70
1797957227 70
1797957232 70
1797957237 70
1797957242 70
1797957247 70
1797957252 68
1797957257 68
```
</details>

---


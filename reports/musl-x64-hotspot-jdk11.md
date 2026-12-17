---
layout: default
title: musl-x64-hotspot-jdk11
---

## musl-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-17 17:11:47 EST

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
| CPU Cores (start) | 13 |
| CPU Cores (end) | 32 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 129 |
| Sample Rate | 2.15/sec |
| Health Score | 134% |
| Threads | 7 |
| Allocations | 48 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 16 |
| Sample Rate | 0.27/sec |
| Health Score | 17% |
| Threads | 4 |
| Allocations | 13 |

<details>
<summary>CPU Timeline (2 unique values: 13-32 cores)</summary>

```
1797545189 13
1797545194 13
1797545199 13
1797545204 13
1797545209 13
1797545214 13
1797545219 13
1797545224 13
1797545229 13
1797545234 13
1797545239 13
1797545244 13
1797545249 13
1797545254 32
1797545259 32
1797545264 32
1797545269 32
1797545274 32
1797545279 32
1797545284 32
```
</details>

---


---
layout: default
title: musl-x64-hotspot-jdk8
---

## musl-x64-hotspot-jdk8 - ❌ FAIL

**Date:** 2026-12-07 12:13:11 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-x64 |
| JVM | hotspot |
| Java | jdk8 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 49 |
| CPU Cores (end) | 32 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 143 |
| Sample Rate | 2.38/sec |
| Health Score | 149% |
| Threads | 8 |
| Allocations | 0 |

#### Scenario 2: Tracer+Profiler ❌
| Metric | Value |
|--------|-------|
| Status | FAIL |
| CPU Samples | 1 |
| Sample Rate | 0.02/sec |
| Health Score | 1% |
| Threads | 1 |
| Allocations | 0 |

<details>
<summary>CPU Timeline (2 unique values: 32-49 cores)</summary>

```
1796663193 49
1796663198 49
1796663203 49
1796663208 32
1796663213 32
1796663218 32
1796663223 32
1796663228 32
1796663233 32
1796663238 32
1796663243 32
1796663248 32
1796663253 32
1796663258 32
1796663263 32
1796663268 32
1796663273 32
1796663278 32
1796663283 32
1796663288 32
```
</details>

---


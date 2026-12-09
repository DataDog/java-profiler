---
layout: default
title: musl-arm64-hotspot-jdk25
---

## musl-arm64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-09 13:19:47 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-arm64 |
| JVM | hotspot |
| Java | jdk25 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 47 |
| CPU Cores (end) | 52 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 84 |
| Sample Rate | 1.40/sec |
| Health Score | 87% |
| Threads | 10 |
| Allocations | 58 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 24 |
| Sample Rate | 0.40/sec |
| Health Score | 25% |
| Threads | 10 |
| Allocations | 26 |

<details>
<summary>CPU Timeline (2 unique values: 47-52 cores)</summary>

```
1796840154 47
1796840159 47
1796840164 47
1796840169 52
1796840174 52
1796840179 52
1796840184 52
1796840189 52
1796840194 52
1796840199 52
1796840204 52
1796840209 52
1796840214 52
1796840219 52
1796840224 52
1796840229 52
1796840234 52
1796840239 52
1796840244 52
1796840249 52
```
</details>

---


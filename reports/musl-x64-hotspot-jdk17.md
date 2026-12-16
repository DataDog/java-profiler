---
layout: default
title: musl-x64-hotspot-jdk17
---

## musl-x64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-16 06:45:09 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-x64 |
| JVM | hotspot |
| Java | jdk17 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 69 |
| CPU Cores (end) | 76 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 112 |
| Sample Rate | 1.87/sec |
| Health Score | 117% |
| Threads | 11 |
| Allocations | 69 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 15 |
| Sample Rate | 0.25/sec |
| Health Score | 16% |
| Threads | 7 |
| Allocations | 14 |

<details>
<summary>CPU Timeline (4 unique values: 67-76 cores)</summary>

```
1797421188 69
1797421193 69
1797421198 69
1797421203 69
1797421208 69
1797421213 69
1797421218 69
1797421223 69
1797421228 69
1797421233 69
1797421238 69
1797421243 69
1797421248 69
1797421253 69
1797421258 69
1797421263 67
1797421268 67
1797421273 67
1797421278 67
1797421283 74
```
</details>

---


---
layout: default
title: musl-x64-hotspot-jdk11
---

## musl-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-16 06:45:09 EST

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
| CPU Cores (start) | 82 |
| CPU Cores (end) | 59 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 139 |
| Sample Rate | 2.32/sec |
| Health Score | 145% |
| Threads | 9 |
| Allocations | 53 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 19 |
| Sample Rate | 0.32/sec |
| Health Score | 20% |
| Threads | 8 |
| Allocations | 6 |

<details>
<summary>CPU Timeline (4 unique values: 59-96 cores)</summary>

```
1797421193 82
1797421198 82
1797421203 82
1797421208 82
1797421213 87
1797421218 87
1797421223 96
1797421228 96
1797421233 96
1797421238 96
1797421243 96
1797421248 96
1797421253 96
1797421258 96
1797421263 96
1797421268 96
1797421273 96
1797421278 96
1797421283 96
1797421288 59
```
</details>

---


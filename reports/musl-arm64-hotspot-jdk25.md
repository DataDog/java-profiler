---
layout: default
title: musl-arm64-hotspot-jdk25
---

## musl-arm64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-18 10:24:30 EST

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
| CPU Cores (start) | 46 |
| CPU Cores (end) | 48 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 74 |
| Sample Rate | 1.23/sec |
| Health Score | 77% |
| Threads | 10 |
| Allocations | 66 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 14 |
| Sample Rate | 0.23/sec |
| Health Score | 14% |
| Threads | 6 |
| Allocations | 19 |

<details>
<summary>CPU Timeline (3 unique values: 46-64 cores)</summary>

```
1797607193 46
1797607198 46
1797607203 64
1797607208 64
1797607213 48
1797607218 48
1797607223 48
1797607228 48
1797607233 48
1797607238 48
1797607243 48
1797607248 48
1797607253 48
1797607258 48
1797607263 48
1797607268 48
1797607273 48
1797607278 48
1797607283 48
1797607288 48
```
</details>

---


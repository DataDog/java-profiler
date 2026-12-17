---
layout: default
title: musl-arm64-hotspot-jdk25
---

## musl-arm64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-17 07:27:04 EST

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
| CPU Cores (start) | 30 |
| CPU Cores (end) | 28 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 76 |
| Sample Rate | 1.27/sec |
| Health Score | 79% |
| Threads | 10 |
| Allocations | 63 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 18 |
| Sample Rate | 0.30/sec |
| Health Score | 19% |
| Threads | 10 |
| Allocations | 16 |

<details>
<summary>CPU Timeline (4 unique values: 23-30 cores)</summary>

```
1797510203 30
1797510208 30
1797510213 30
1797510218 30
1797510223 30
1797510228 30
1797510233 30
1797510238 30
1797510243 30
1797510248 30
1797510253 25
1797510258 25
1797510263 25
1797510268 25
1797510273 25
1797510278 25
1797510283 25
1797510289 25
1797510294 23
1797510299 23
```
</details>

---


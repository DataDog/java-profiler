---
layout: default
title: glibc-arm64-hotspot-jdk25
---

## glibc-arm64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-22 11:23:24 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-arm64 |
| JVM | hotspot |
| Java | jdk25 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 26 |
| CPU Cores (end) | 42 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 78 |
| Sample Rate | 1.30/sec |
| Health Score | 81% |
| Threads | 10 |
| Allocations | 73 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 34 |
| Sample Rate | 0.57/sec |
| Health Score | 36% |
| Threads | 12 |
| Allocations | 13 |

<details>
<summary>CPU Timeline (3 unique values: 26-46 cores)</summary>

```
1797956157 26
1797956162 26
1797956167 46
1797956172 46
1797956177 46
1797956182 46
1797956187 46
1797956192 46
1797956197 46
1797956202 46
1797956207 46
1797956212 46
1797956217 46
1797956222 46
1797956227 46
1797956232 46
1797956237 46
1797956242 46
1797956247 46
1797956252 46
```
</details>

---

